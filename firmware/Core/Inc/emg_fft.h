#ifndef EMG_FFT_H
#define EMG_FFT_H

#include <stdint.h>

#define EMG_SAMPLE_RATE_HZ 2000U
#define FFT_SIZE 256U
#define FFT_BINS (FFT_SIZE / 2U + 1U)

typedef struct {
    uint16_t adc;
    uint16_t iir;
    uint16_t fir;
    uint16_t envolvente;
} EMG_FFT_Muestra;

extern volatile float fftMagnitud[FFT_BINS];
extern EMG_FFT_Muestra fftMuestras[FFT_SIZE];
extern volatile uint32_t fftIndiceInicial;
extern volatile float frecuenciaDominanteHz;
extern volatile float amplitudDominanteV;
extern volatile uint32_t fftActualizaciones;

void EMG_FFT_Init(float escala);
void EMG_FFT_PushSample(EMG_FFT_Muestra sample, uint32_t indice);
void EMG_FFT_Process(void);

#endif
