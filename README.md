<div align="center">

# ELECTROMIOGRAMA · EMG

### Sistema de adquisición y procesamiento de señales electromiográficas

**Universidad Nacional de Piura**  
Ingeniería Electrónica y Telecomunicaciones · Procesamiento Digital de Señales I (EE3407)

[Informe técnico](documentacion/Informe_EMG.pdf) · [Presentación](documentacion/Presentacion_EMG.pdf) · [Firmware](firmware/EMG_ADC_BUZZER_2/) · [MATLAB](matlab/MATLAB_EMG/)

<img src="hardware/PCB_implementada.png" alt="Placa electrónica EMG implementada por el equipo" width="580">

*Prototipo de acondicionamiento analógico implementado en PCB.*

</div>

| ADC | Muestreo | FFT | Resolución frecuencial |
| :---: | :---: | :---: | :---: |
| **12 bits** | **2000 Hz** | **256 muestras** | **7,8125 Hz** |

## Sobre el proyecto

El sistema permite adquirir la actividad eléctrica muscular mediante electrodos de superficie, acondicionar la señal y digitalizarla con la tarjeta **NUCLEO-G474RE**. El STM32 ejecuta filtros digitales y la FFT en tiempo real; LabVIEW visualiza los picos de amplitud y MATLAB permite analizar las señales y comparar los resultados.

## Arquitectura del sistema

```mermaid
flowchart LR
    E["Electrodos"] --> A["AD620"]
    A --> C["Filtrado y<br/>acondicionamiento"]
    C --> S["STM32<br/>ADC + DMA"]
    S --> D["FIR · IIR · FFT"] --> M["MATLAB"]
    S --> L["LabVIEW"]
    S --> B["Buzzer"]
```

### Acondicionamiento analógico

| Etapa | Función |
|---|---|
| Fuente simétrica ±5 V | Alimentación mediante MC34063. |
| AD620 · 106 V/V | Amplificación diferencial y rechazo de modo común. |
| Notch · 60 Hz | Atenuación de la interferencia de la red eléctrica. |
| Pasa banda · 22–220 Hz | Selección de la banda nominal de diseño. |
| Amplificación final · 3,5 V/V | Ajuste de amplitud. |
| Offset · 1 V | Desplazamiento de la señal hacia el rango del ADC (0–3,3 V). |

Los valores analógicos son nominales de diseño; se debe verificar su correspondencia con los componentes de la placa definitiva.

### Procesamiento digital

| Parámetro | Configuración |
|---|---|
| Microcontrolador | STM32G474RE · ADC1, pin PA0 |
| Adquisición | TIM6 a 2000 Hz, DMA circular de 40 muestras por bloque |
| IIR | `y[n] = 0.7x[n] + 0.3y[n-1]` |
| FIR | `z[n] = (x[n] + x[n-1])/2` (media móvil) |
| Envolvente | Rectificación respecto a 1 V y promedio de 100 muestras (50 ms) |
| FFT | Radix-2, eliminación de continua y ventana Hann; 129 componentes de 0 a 1000 Hz |
| Comunicación | UART a 115200 baudios, 8N1 |
| Buzzer | PA8; umbral de 1,2 V en una ventana de 300 ms |

## Resultados

<div align="center">
<img src="resultados/Espectro_captura_banco.jpg" alt="Espectro medio obtenido en MATLAB con la captura de banco" width="650">

*Espectro de la captura de banco sin electrodos: componente dominante de 31,25 Hz.*
</div>

| Criterio de comparación | IIR | FIR |
|---|---:|---:|
| Atenuación de 800–950 Hz (dB) | 5,21 | **12,60** |
| Retardo a 100 Hz (ms) | **0,188** | 0,250 |
| SNR de salida (dB) | 7,34 | **9,09** |
| Operaciones aritméticas/s | 6000 | **4000** |

La SNR inicial de 5,07 dB corresponde a una **prueba sintética** con referencia conocida. El retardo se obtiene del modelo teórico y el costo computacional es un conteo aritmético, no un tiempo de ejecución medido. La atenuación de 800–950 Hz corresponde a la captura de banco.

En el **registro con electrodos**, se identificó una frecuencia dominante de **117,19 Hz** con una amplitud acondicionada de **27,15 mV pico**. Este valor describe la ventana analizada y no implica un diagnóstico fisiológico.

[Comparación temporal](resultados/Comparacion_temporal.jpg) · [Magnitud y retardo](resultados/Magnitud_retardo.jpg) · [Registro con electrodos](resultados/Espectro_con_electrodos.png)

## Estructura del repositorio

| Carpeta | Contenido |
|---|---|
| [hardware/](hardware/) | Acondicionamiento analógico y PCB. |
| [firmware/](firmware/) | Proyecto STM32CubeIDE, código fuente, drivers y firmware compilado. |
| [matlab/](matlab/) | Scripts, Live Script y captura de banco. |
| [labview/](labview/) | Diagrama VISA y documentación de visualización. |
| [resultados/](resultados/) | Evidencias y resultados del procesamiento. |
| [documentacion/](documentacion/) | Informe final y diapositivas. |

## Puesta en marcha

**STM32:** importar el proyecto `EMG_ADC_BUZZER_2` en STM32CubeIDE 2.3.0, compilarlo y cargarlo en la NUCLEO-G474RE. También se incluye el archivo HEX. Los pines y el protocolo serial se explican en la [guía del firmware](firmware/EMG_ADC_BUZZER_2/LEEME.md).

**MATLAB:** abrir la carpeta [MATLAB_EMG](matlab/MATLAB_EMG/) como carpeta actual y ejecutar:

```matlab
% Comparación FIR/IIR mediante una señal sintética
resumen = comparar_filtros();

% Monitor en vivo (usar el COM real del ST-LINK)
serialportlist("available")
captura = monitor_emg("COM25");
```

Para analizar la captura experimental sin placa, ejecutar `comparacion_emg.mlx` y mantener `captura_prueba_sin_electrodos.mat` en la misma carpeta.

**LabVIEW:** utiliza USART1 mediante un adaptador USB–TTL independiente, a 115200 baudios. Recibe un máximo en mV por cada bloque de 40 muestras: **50 lecturas/s nominales**. Consultar la [guía y el diagrama VISA](labview/README.md).

## Equipo

- Canales More, Allison Fabiana
- Nizama Lopez, Leonardo Lennin
- Rodriguez Tineo, Alexi Yampier
- Salazar Sandoval, Franco Adriano

**Docente:** Ing. Roosebelt Yonatan Carmen Aguirre, Msc.

---

**Estado del repositorio:** código STM32, código MATLAB, captura de banco, documentación y resultados disponibles. Pendientes de incorporar: archivos originales editables de Proteus, PCB y `PDS.vi` de LabVIEW.

> **Nota de seguridad:** prototipo académico, no dispositivo médico. Realizar las pruebas de banco con una fuente aislada. El uso de electrodos sobre una persona requiere aislamiento eléctrico y una evaluación de seguridad apropiada.
