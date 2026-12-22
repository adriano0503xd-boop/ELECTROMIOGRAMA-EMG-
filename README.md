# ELECTROMIOGRAMA (EMG)

## Sistema de adquisición y procesamiento de señales electromiográficas

**Universidad Nacional de Piura**  
Ingeniería Electrónica y Telecomunicaciones  
Procesamiento Digital de Señales I — EE3407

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

## Integrantes

- Canales More, Allison Fabiana
- Nizama Lopez, Leonardo Lennin
- Rodriguez Tineo, Alexi Yampier
- Salazar Sandoval, Franco Adriano

## Docente

Ing. Roosebelt Yonatan Carmen Aguirre, Msc.

---

Universidad Nacional de Piura — 2026

Proyecto desarrollado con fines académicos. Los valores analógicos son nominales de diseño y el prototipo no constituye un dispositivo médico validado.
