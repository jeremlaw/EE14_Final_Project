#include <stdio.h>
#include "serial.h"
#include "analog.h"
#include <math.h>

// #define SAMPLE_RATE 22050
#define SAMPLE_RATE 8000
#define SAMPLE_SIZE 16

static const uint16_t sine_table[64] = {
    2048, 2248, 2447, 2642, 2831, 3013, 3185, 3346,
    3495, 3630, 3750, 3853, 3939, 4007, 4056, 4085,
    4095, 4085, 4056, 4007, 3939, 3853, 3750, 3630,
    3495, 3346, 3185, 3013, 2831, 2642, 2447, 2248,
    2048, 1847, 1648, 1453, 1264, 1082, 910, 749,
    600, 465, 345, 242, 156, 88, 39, 10,
    0, 10, 39, 88, 156, 242, 345, 465,
    600, 749, 910, 1082, 1264, 1453, 1648, 1847
};

/* This is the Phase Accumulator */
// Since phase is a 32-bit number, the top 6 bits gives the table index
static volatile uint32_t phase = 0;
static volatile uint32_t phase_inc = 0;
static volatile uint32_t amplitude = 4095;

// static uint32_t freq_to_phase(uint32_t adc_val)
// {
//     // sqrt linearizes the sensor's inverse response
//     float normalized = (float)adc_val / 4095.0f;
//     float linearized = sqrtf(normalized);
//     uint32_t freq = 20 + (uint32_t)((linearized) * 400.0f);
//     return (freq * 64 * 256) / SAMPLE_RATE;
// }

static uint32_t freq_to_phase(uint32_t adc_val)
{
    // mapping 0-4095 -> 100-2000 Hz
    // incrementing = freq * TABLE_SIZE * FRAC_SCALE / SAMPLE_RATE
    //              = freq * 64 * 256 / 22050
    uint32_t freq = 50 + (adc_val * 500) / 4095;
    return (freq * 64 * 256) / SAMPLE_RATE;
}

// TIM6 is a basic timer, perfect for DAC triggering
void timer_init(void) {
    RCC->APB1ENR1 |= RCC_APB1ENR1_TIM6EN;
    
    // At 4MHz SYSCLK, to get 22050Hz sample rate:
    // period = 4,000,000 / 22050 = ~180
    TIM6->PSC = 0;          // no prescaler
    // TIM6->ARR = 180;        // auto reload value
    TIM6->ARR = 499;        // auto reload value
    TIM6->DIER |= TIM_DIER_UIE;  // enable update interrupt
    TIM6->CR1  |= TIM_CR1_CEN;   // start timer
    
    NVIC_SetPriority(TIM6_DAC_IRQn, 0);

    NVIC_EnableIRQ(TIM6_DAC_IRQn);
}

// This fires exactly 22050 times per second
void TIM6_DAC_IRQHandler(void) {
    // TIM6->SR &= ~TIM_SR_UIF;  // clear interrupt flag
    
    // uint32_t index = (phase >> 8) & 0x3F;
    // uint32_t sample = (sine_table[index] * amplitude) >> 12;

    // phase += phase_inc;
    // uint32_t index = (phase >> 8) & 0x3F;
    // // dac_write(sample);

    // int32_t centered = (int32_t)sine_table[index] - 2048;
    // int32_t scaled = (centered * (int32_t)amplitude) >> 12;
    // uint32_t sample = (uint32_t)(scaled + 2048);

    // dac_write(sample);

    TIM6->SR &= ~TIM_SR_UIF;  // clear interrupt flag

    uint32_t index = (phase >> 8) & 0x3F;
    uint32_t sample = sine_table[index];

    // scale around midpoint
    int32_t centered = (int32_t)sample - 2048;
    int32_t scaled = (centered * (int32_t)amplitude) >> 12;
    sample = (uint32_t)(scaled + 2048);

    dac_write(sample);
    phase += phase_inc;
}

int main(void)
{
    host_serial_init();
    ADC_Init();
    dac_init();
    uint32_t pitch, volume;
    timer_init();

    // uint32_t counter = 0;
    // while (1) {
    //     volume = ADC_2Ch_Read(&pitch);
    //     //printf("%ld    %ld\n", pitch, volume);

    //     uint32_t delay = 4095 - pitch;
    //     delay = (delay >> 4) + 5;
    //     DAC1->DHR12R1 = 4095 - volume;
    //     for (volatile uint32_t i = 0; i < delay; i++);
    //     DAC1->DHR12R1 = 0;
    //     for (volatile uint32_t i = 0; i < delay; i++);
    // }

    // TIM6->CR1 &= ~TIM_CR1_CEN;
    // dac_write(2048);
    // while(1);

    static uint32_t smooth_pitch  = 2048;
    static uint32_t smooth_volume = 2048;

    while (1) {
        volume = ADC_2Ch_Read(&pitch);

        //printf("%ld, %ld\n", pitch, volume);
        

        smooth_pitch  = (smooth_pitch  * (SAMPLE_SIZE - 1) + pitch)  / SAMPLE_SIZE;
        smooth_volume = (smooth_volume * (SAMPLE_SIZE - 1) + volume) / SAMPLE_SIZE;

        phase_inc = freq_to_phase(smooth_pitch);
        amplitude = 4095 - smooth_volume;
        // if (smooth_volume > 2000) {
        //     amplitude = 0;  // silence below this distance
        // } else {
        //     amplitude = 2000 - smooth_volume;  // linear from 3500 down to 0
        // }
        // amplitude = (smooth_volume >= 4095) ? 0 : (4095 - smooth_volume);
        printf("%ld\n", smooth_volume);
        for (volatile int i = 0; i < 500; i++);  // slow ADC reads
    }   

    // int vol_samples[SAMPLE_SIZE] = {0};
    // int pitch_samples[SAMPLE_SIZE] = {0};
    // int buf_index = 0;
   
    // int cum_vol = 0;
    // int cum_pitch = 0;
    
    // for (int i = 0; i < SAMPLE_SIZE; i++) {
    //     volume = ADC_2Ch_Read(&pitch);
    //     vol_samples[i] = volume;
    //     pitch_samples[i] = pitch;
    //     cum_vol += volume;
    //     cum_pitch += pitch;
    // }


    // while (1) {
    //     volume = ADC_2Ch_Read(&pitch);

    //     printf("%ld, %ld\n", pitch, volume);

    //     cum_vol -= vol_samples[buf_index];
    //     cum_pitch -= pitch_samples[buf_index];

    //     vol_samples[buf_index] = volume;
    //     pitch_samples[buf_index] = pitch;

    //     buf_index = (buf_index + 1) % SAMPLE_SIZE;

    //     cum_vol += volume;
    //     cum_pitch += pitch;
    //     // int cum_vol = 0;
    //     // int cum_pitch = 0;

    //     // for (int i = 0; i < SAMPLE_SIZE; i++) {
    //     //     cum_vol += vol_samples[i];
    //     //     cum_pitch += pitch_samples[i];
    //     // }

    //     phase_inc = freq_to_phase(cum_pitch / SAMPLE_SIZE);
    //     amplitude = 4095 - (cum_vol / SAMPLE_SIZE);
    //     //for (volatile int i = 0; i < 10000; i++);  // slow down more
    //     // if (++counter >= 256) {
    //     //     counter = 0;
    //     //     volume = ADC_2Ch_Read(&pitch);
    //     //     phase_inc = freq_to_phase(pitch);
    //     //     amplitude = 4095 - volume;
    //     // }
    // }

    // while (1)
    // {
    //     // if ((phase & 0xFF00) == 0)
    //     // { // ~256 iterations
    //     //     volume = ADC_2Ch_Read(&pitch);
    //     //     phase_inc = freq_to_phase(pitch);
    //     //     amplitude = volume; // 0-4095
    //     // }
    //     if (++counter >= 256)
    //     {
    //         counter = 0;
    //         volume = ADC_2Ch_Read(&pitch);
    //         phase_inc = freq_to_phase(pitch);
    //         amplitude = 4095 - volume; // 0-4095
    //     }

    //     phase += phase_inc;

    //     // --- looking up sine value --- //
    //     // shift right 8 to remove fractional bits then mask
    //     uint32_t index = (phase >> 8) & 0x3F;
    //     uint32_t sample = sine_table[index];

    //     // uint32_t centered = (int32_t)sample - 2048;
    //     // int32_t scaled = (centered * (int32_t)amplitude) >> 12;
    //     // sample = (uint32_t)(scaled + 2048);
    //     // --- Scaling by Volume --- //
    //     // shoft right 12 to bring it back to 0-4095 range
    //     sample = (sample * amplitude) >> 12;

    //     dac_write(sample);
    //     //for (volatile int i = 0; i < 10; i++);
    // } 
}
