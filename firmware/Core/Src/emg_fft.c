/* FFT en la NUCLEO (video 6): implementación radix-2 en C. */
#include "emg_fft.h"
#include <math.h>

#define PI 3.14159265358979323846f

/* Variables de espectro visibles desde el depurador. */
volatile float fftMagnitud[FFT_BINS];
EMG_FFT_Muestra fftMuestras[FFT_SIZE];
volatile uint32_t fftIndiceInicial;
volatile float frecuenciaDominanteHz;
volatile float amplitudDominanteV;
volatile uint32_t fftActualizaciones;

static volatile EMG_FFT_Muestra captura[FFT_SIZE];
static volatile uint32_t capturaInicio;
static volatile uint32_t capturaLista;
static uint32_t posicion;
static float ventana[FFT_SIZE];
static float real[FFT_SIZE], imag[FFT_SIZE];
static float escala_v, escala_fft;

/* 1. Preparar la ventana Hann y su factor de escala de amplitud. */
void EMG_FFT_Init(float escala)
{
    escala_v = escala;
    float suma = 0.0f;
    for (uint32_t i = 0U; i < FFT_SIZE; ++i)
    {
        ventana[i] = 0.5f - 0.5f * cosf(2.0f * PI * i / (FFT_SIZE - 1U));
        suma += ventana[i];
    }
    escala_fft = 2.0f / suma;
}

/* 2. Reunir 256 muestras consecutivas y proteger la ventana completa
 * hasta que el bucle principal la copie. */
void EMG_FFT_PushSample(EMG_FFT_Muestra sample, uint32_t indice)
{
    if (capturaLista == 0U)
    {
        if (posicion == 0U)
            capturaInicio = indice;
        captura[posicion++] = sample;
        if (posicion == FFT_SIZE)
        {
            posicion = 0U;
            capturaLista = 1U;
        }
    }
}

void EMG_FFT_Process(void)
{
    if (capturaLista == 0U)
        return;

    /* 3. Copiar la ventana, restar su promedio y aplicar Hann. */
    float media = 0.0f;
    fftIndiceInicial = capturaInicio;
    for (uint32_t i = 0U; i < FFT_SIZE; ++i)
    {
        fftMuestras[i] = captura[i];
        real[i] = (float)fftMuestras[i].adc * escala_v;
        media += real[i];
    }
    capturaLista = 0U;
    media /= FFT_SIZE;
    for (uint32_t i = 0U; i < FFT_SIZE; ++i)
    {
        real[i] = (real[i] - media) * ventana[i];
        imag[i] = 0.0f;
    }

    /* 4. Calcular la FFT: inversión de bits seguida de las mariposas. */
    for (uint32_t i = 1U, j = 0U; i < FFT_SIZE; ++i)
    {
        uint32_t bit = FFT_SIZE / 2U;
        while ((j & bit) != 0U)
        {
            j ^= bit;
            bit >>= 1U;
        }
        j ^= bit;
        if (i < j)
        {
            float temp = real[i];
            real[i] = real[j];
            real[j] = temp;
        }
    }

    for (uint32_t largo = 2U; largo <= FFT_SIZE; largo *= 2U)
    {
        float wr = cosf(-2.0f * PI / largo);
        float wi = sinf(-2.0f * PI / largo);
        for (uint32_t inicio = 0U; inicio < FFT_SIZE; inicio += largo)
        {
            float ur = 1.0f, ui = 0.0f;
            for (uint32_t j = 0U; j < largo / 2U; ++j)
            {
                uint32_t a = inicio + j;
                uint32_t b = a + largo / 2U;
                float tr = ur * real[b] - ui * imag[b];
                float ti = ur * imag[b] + ui * real[b];
                real[b] = real[a] - tr;
                imag[b] = imag[a] - ti;
                real[a] += tr;
                imag[a] += ti;
                float nr = ur * wr - ui * wi;
                ui = ur * wi + ui * wr;
                ur = nr;
            }
        }
    }

    /* 5. Obtener 129 magnitudes entre 0 y 1000 Hz, separadas 7,8125 Hz. */
    float mayor = 0.0f;
    uint32_t bin = 0U;
    fftMagnitud[0] = 0.0f;
    for (uint32_t i = 1U; i <= FFT_SIZE / 2U; ++i)
    {
        float magnitud = sqrtf(real[i] * real[i] + imag[i] * imag[i]) * escala_fft;
        if (i == FFT_SIZE / 2U)
            magnitud *= 0.5f;
        fftMagnitud[i] = magnitud;
        if (magnitud > mayor)
        {
            mayor = magnitud;
            bin = i;
        }
    }
    /* Un pico inferior a un LSB no representa una frecuencia medible. */
    if (mayor < escala_v)
    {
        mayor = 0.0f;
        bin = 0U;
    }
    frecuenciaDominanteHz = bin * (float)EMG_SAMPLE_RATE_HZ / FFT_SIZE;
    amplitudDominanteV = mayor;
    fftActualizaciones++;
}
