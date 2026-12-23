# ELECTROMIOGRAMA (EMG)

## Sistema de adquisición y procesamiento de señales electromiográficas

**Universidad Nacional de Piura**  
Ingeniería Electrónica y Telecomunicaciones  
Procesamiento Digital de Señales I — EE3407

## Integrantes

- Canales More, Allison Fabiana
- Nizama Lopez, Leonardo Lennin
- Rodriguez Tineo, Alexi Yampier
- Salazar Sandoval, Franco Adriano

## Docente

Ing. Roosebelt Yonatan Carmen Aguirre, Msc.

## Descripción del proyecto

El presente proyecto consiste en el diseño e implementación de un sistema de adquisición y procesamiento de señales electromiográficas (EMG), orientado al estudio de la actividad eléctrica muscular.

El sistema integra etapas de amplificación, filtrado y acondicionamiento analógico, adquisición mediante el STM32 y procesamiento digital, utilizando LabVIEW y MATLAB para la visualización y evaluación de los resultados.

## Objetivos

- Diseñar e implementar un circuito de acondicionamiento analógico para señales EMG.
- Digitalizar la señal mediante el ADC integrado del STM32.
- Obtener el espectro de frecuencia mediante la FFT.
- Implementar y comparar filtros digitales FIR e IIR en tiempo real.
- Evaluar la relación señal-ruido, atenuación, retardo y costo computacional.
- Obtener un parámetro espectral de la actividad muscular.

## Acondicionamiento analógico

| Etapa | Características |
|---|---|
| Fuente de alimentación | ±5 V — MC34063 |
| Amplificador de instrumentación | AD620 |
| Ganancia inicial | 106 V/V |
| Filtro Notch | 60 Hz |
| Filtro pasa banda | 22–220 Hz nominal |
| Amplificación final | 3,5 V/V |
| Offset | 1 V |

## Adquisición y procesamiento digital

| Parámetro | Configuración |
|---|---|
| Tarjeta de desarrollo | NUCLEO-G474RE |
| Microcontrolador | STM32G474RE |
| Resolución del ADC | 12 bits |
| Frecuencia de muestreo | 2000 Hz |
| Niveles de cuantificación | 4096 |
| Transferencia de datos | DMA |
| Tamaño de bloque | 40 muestras |
| FFT | 256 muestras |
| Ventana | Hann |
| Resolución frecuencial | 7,8125 Hz |
| Espectro unilateral | 0–1000 Hz |
| Comunicación serial | 115200 baudios |

## Filtros digitales

Se implementaron dos alternativas de filtrado digital directamente en el STM32:

- **IIR:** filtro recursivo de primer orden que utiliza la muestra actual y la salida anterior.
- **FIR:** filtro de media móvil de dos muestras consecutivas.

Ambos filtros se ejecutan en tiempo real sobre las mismas muestras del ADC, permitiendo evaluar y comparar sus características.

## Visualización y análisis

### LabVIEW

Permite visualizar los picos de amplitud de la señal adquirida mediante comunicación serial. Recibe el máximo de cada bloque de 40 muestras, con una actualización nominal de 50 lecturas por segundo.

### MATLAB

Permite visualizar la señal original, las salidas de los filtros digitales, la envolvente y el espectro frecuencial, además de verificar los cálculos realizados en el STM32.

## Resultados

| Parámetro | IIR | FIR |
|---|---:|---:|
| Atenuación 800–950 Hz (dB) | 5,21 | 12,60 |
| Retardo a 100 Hz (ms) | 0,188 | 0,250 |
| SNR de salida (dB) | 7,34 | 9,09 |
| Operaciones aritméticas/s | 6000 | 4000 |

La evaluación de SNR se realizó mediante una señal sintética con referencia conocida. El costo computacional corresponde al conteo de operaciones aritméticas, no al tiempo de ejecución.

En la adquisición con electrodos se identificó una frecuencia dominante de 117,19 Hz, con una amplitud de 27,15 mV pico en la señal acondicionada.

## Herramientas utilizadas

- Proteus
- STM32CubeIDE
- MATLAB
- LabVIEW
- Lenguaje C

---

Universidad Nacional de Piura — 2026


## Detalles para reproducir el proyecto

### Descripción general del proyecto

El sistema adquiere electromiografía de superficie de un canal y permite estudiar la señal en el tiempo y en frecuencia. La PCB amplifica y acondiciona la entrada diferencial. La NUCLEO-G474RE digitaliza la salida, aplica los filtros FIR e IIR en paralelo y calcula la envolvente y la FFT. LabVIEW muestra los picos por bloque, mientras que MATLAB visualiza ventanas de la señal y permite comparar los filtros con datos de banco o con un estímulo sintético.

### Hardware de acondicionamiento de señal

- El diseño utiliza dos entradas de medición y una referencia de señal. La fuente simétrica con MC34063 alimenta la sección analógica con rieles nominales de +5 V y −5 V.
- El AD620 amplifica la diferencia de potencial de las entradas. Una resistencia de ganancia de 470 Ω fija aproximadamente 106 V/V.
- El filtro de rechazo de 60 Hz atenúa la interferencia de la red. El pasa banda activo inversor usa 22 kΩ y 330 nF en la entrada, y 33 kΩ y 22 nF en la realimentación. Sus frecuencias características nominales son 21,9 y 219,2 Hz.
- La última etapa amplifica aproximadamente 3,5 V/V y añade un offset nominal de 1 V. Antes de conectar la salida acondicionada a PA0 (A0), comprobar con una señal de banco que se mantiene en el rango del ADC, de 0 V a VDDA (nominalmente 3,3 V).

| Archivo | Contenido |
|---|---|
| [EMG.kicad_pro](hardware/kicad/EMG.kicad_pro) y [EMG.kicad_pcb](hardware/kicad/EMG.kicad_pcb) | Proyecto y trazado editable de la PCB |
| [Biblioteca de huellas](hardware/kicad/Huellas_EMG.pretty/) y [modelo del jack](hardware/kicad/Jack.wrl) | Dependencias locales del proyecto KiCad |
| [Vista 3D](hardware/kicad/Vista_3D.png) y [diseño de pistas](hardware/kicad/pistas.png) | Vistas para identificar el montaje y el cobre |
| [PDS1.pdsprj](hardware/proteus/PDS1.pdsprj) | Esquema del acondicionamiento analógico en Proteus |
| [FUENTE DUAL.pdsprj](hardware/proteus/FUENTE%20DUAL.pdsprj) | Esquema de la fuente simétrica en Proteus |

### Firmware

El proyecto [EMG_ADC_BUZZER_2](firmware/) incluye el [archivo de configuración de CubeMX](firmware/EMG_ADC_BUZZER_2.ioc), los drivers y el [HEX de la entrega](firmware/EMG_ADC_BUZZER_2.hex). En [main.c](firmware/Core/Src/main.c), TIM6 dispara ADC1 en PA0 a 2000 Hz. VREFINT se mide al inicio para estimar VDDA. Las interrupciones del DMA circular entregan 40 muestras por mitad de búfer cada 20 ms.

El IIR usa `y[n] = 0.7·x[n] + 0.3·y[n−1]` y el FIR usa `z[n] = (x[n] + x[n−1])/2`. Ambos conservan sus estados entre bloques. La envolvente promedia 100 muestras de la señal IIR rectificada respecto a 1 V. El buzzer activo alto en PA8 responde a un máximo superior a 1,2 V en una ventana de 300 ms.

La [FFT radix-2](firmware/Core/Src/emg_fft.c) opera sobre 256 muestras consecutivas del ADC. El firmware resta la media, aplica una ventana Hann y calcula 129 componentes entre 0 y 1000 Hz, separadas por 7,8125 Hz.

| Aplicación | Enlace con el STM32 | Datos |
|---|---|---|
| LabVIEW | USART1 TX en PA9 (D8), mediante un adaptador USB–TTL de 3,3 V | Una línea de texto con el máximo en mV por bloque y terminación CR/LF. Cadencia nominal de 50 lecturas/s. |
| MATLAB | LPUART1 por el puerto virtual de ST-LINK | Tramas `EMG2` con ADC, IIR, FIR, envolvente, espectro, VREF e índice inicial de la ventana. |

Ambas interfaces usan 115200 baudios, 8 bits, sin paridad y un bit de parada. MATLAB solicita las tramas binarias al abrir el monitor. Por el tiempo de transmisión, pueden existir saltos entre ventanas. El índice de inicio de cada trama permite identificarlos.

### Requerimientos y pasos de reproducción

| Herramienta | Versión y dependencias |
|---|---|
| KiCad | 10.0.7 para abrir la PCB. Instalar los modelos 3D estándar de KiCad para visualizar los componentes en 3D. |
| Proteus | Proteus 9 Professional como entorno de referencia. Los proyectos conservan las revisiones de guardado `817` (`PDS1`) y `813` (`FUENTE DUAL`). |
| STM32CubeIDE | 2.3.0, con GNU Tools for STM32 14.3.Rel1 |
| STM32CubeMX | 6.19.0, con STM32CubeG4 1.6.3 para editar la configuración `.ioc` |
| Bibliotecas de firmware | Drivers HAL STM32G4 1.2.7 y CMSIS incluidos, más la biblioteca matemática estándar de C (`libm`). La FFT está implementada en el proyecto. |
| MATLAB | R2020b o posterior para los scripts `.m`, sin toolboxes adicionales. El Live Script de la entrega está guardado en R2026b (26.2.0.3386108). |
| LabVIEW | LabVIEW 2026 Q3 de 64 bits y NI-VISA 26.5.0 con soporte serie como entorno de referencia. También se necesita el controlador del adaptador USB–TTL. |

1. Abrir los proyectos de Proteus para revisar las etapas y abrir la PCB en KiCad para inspeccionar el diseño. Usar una señal de prueba de banco sin electrodos para comprobar el offset y la amplitud antes de adquirir con el STM32.
2. En STM32CubeIDE, usar **File → Import → General → Existing Projects into Workspace** y seleccionar `firmware/`. Compilar `EMG_ADC_BUZZER_2` y cargarlo en la NUCLEO-G474RE mediante ST-LINK. Como alternativa, programar el HEX de la entrega con STM32CubeProgrammer.
3. En MATLAB, abrir [matlab/](matlab/) como carpeta actual. Ejecutar el siguiente bloque para comprobar el procesamiento sin placa.

   ```matlab
   captura = monitor_emg("simulacion");
   resumen = comparar_filtros();
   ```

   Para analizar la captura de banco, abrir [comparacion_emg.mlx](matlab/comparacion_emg.mlx) junto a [captura_prueba_sin_electrodos.mat](matlab/captura_prueba_sin_electrodos.mat). Para adquirir en vivo, ejecutar `serialportlist("available")` y pasar el COM real del ST-LINK a `monitor_emg`, por ejemplo `captura = monitor_emg("COM5")`. Cerrar la figura para recuperar la última ventana y ejecutar `comparar_filtros(captura)`.
4. Para la prueba de banco con [PDS.vi](labview/PDS.vi), conectar D8 al RX del adaptador USB–TTL de 3,3 V y unir GND. Dejar TX y VCC del adaptador sin conectar a la placa. Seleccionar el COM del adaptador en **PUERTOS-COM** y ejecutar el VI. El puerto debe estar configurado a 115200, 8N1, sin control de flujo y con terminación LF (`0x0A`) para la lectura. MATLAB puede usar en simultáneo el COM del ST-LINK. Consultar el [manual de la NUCLEO](https://www.st.com/resource/en/user_manual/um2505-stm32g4-nucleo64-boards-mb1367-stmicroelectronics.pdf) y la [referencia del puerto serie de NI-VISA](https://www.ni.com/docs/sw-UG/bundle/labview-api-ref/page/vi-lib/instr/visa-llb/visa-configure-serial-port-instr-vi.html).
