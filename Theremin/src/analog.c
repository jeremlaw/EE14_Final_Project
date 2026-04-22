/***************************************************************************
 * analog.c
 * April 2026
 * Helper functions for using STM32L432KC's ADC and DAC in EE14 final project
 * Authors: Jeremy Lawrence, Alp Hosgor, and Selin Tuncay
 * Based on work from Joel Grodstein
 *   (https://www.ece.tufts.edu/ee/193EMD/labs/common/ADC_DAC.c)
 **************************************************************************/
#include "stm32l432xx.h"

/***************************************************************************
 * Initializes ADC to read from pins A0 and A1.
 * Notes:
 *   Uses ADC1, the only ADC provided by the Nucleo STM32L432KC board.
 *   Initialization takes at least as long as the ADC startup time (20us)
 *   Sets ADC sample time to 24.5 clock cycles on both channels
 **************************************************************************/
void ADC_Init(void) {
    RCC->AHB2ENR |= RCC_AHB2ENR_ADCEN; // Enable ADC clock

    // Set ADC's clock source to SYSCLK (11)
    RCC->CCIPR &= ~RCC_CCIPR_ADCSEL;

    RCC->CCIPR |= (0b11 << RCC_CCIPR_ADCSEL_Pos);

    // Configure A0 and A1 to analog mode (11)
    RCC->AHB2ENR |= RCC_AHB2ENR_GPIOAEN;
    GPIOA->MODER |= (0b11 << GPIO_MODER_MODE0_Pos);
    GPIOA->MODER |= (0b11 << GPIO_MODER_MODE1_Pos);

    ADC1->CR &= ~ADC_CR_DEEPPWD;  // Exit deep-power-down mode
    ADC1->CR |=  ADC_CR_ADVREGEN; // Enable voltage regulator
    for (volatile int i = 0; i < 100; i++); // Startup time ~20us

    // Disable ADC and launch calibration in single-ended input mode
    ADC1->CR &= ~(ADC_CR_ADEN | ADC_CR_ADCALDIF);
    ADC1->CR |= ADC_CR_ADCAL;        // Start calibration
    while (ADC1->CR & ADC_CR_ADCAL); // Wait until end of calibration

    ADC1->ISR |= ADC_ISR_ADRDY; // Clear ready bit
    ADC1->CR  |= ADC_CR_ADEN;   // Re-enable ADC
    while (!(ADC1->ISR & ADC_ISR_ADRDY)); // Wait until ADC is ready

    // ADC regular sequence: 2 conversions, channels 5 (A0) and 6 (A1)
    ADC1->SQR1 = (1U << ADC_SQR1_L_Pos)    // Set sequence length to 2 (0001)
               | (5U << ADC_SQR1_SQ1_Pos)  // First conversion: channel 5
               | (6U << ADC_SQR1_SQ2_Pos); // Second conversion: channel 6

    // Set ADC sample time to 24.5 ADC clock cycles on both channels
    ADC1->SMPR1 = (3U << ADC_SMPR1_SMP5_Pos)
                | (3U << ADC_SMPR1_SMP6_Pos);
}

/***************************************************************************
 * Reads analog input from two ADC channels.
 * Notes:
 *   The v1 points to the first value and the return value is the second.
 *   Uses ADC1, the only ADC provided by the Nucleo STM32L432KC board.
 **************************************************************************/
uint32_t ADC_2Ch_Read(uint32_t *v1) {
    ADC1->CR |= ADC_CR_ADSTART; // Start regular conversion sequence

    while (!(ADC1->ISR & ADC_ISR_EOC)); // Wait until end of conversion
    *v1 = ADC1->DR; // Reading the data register automatically clears EOC flag

    while (!(ADC1->ISR & ADC_ISR_EOC)); // Wait until end of conversion
    return ADC1->DR;
}

/* Initializes DAC to output to pin A3 */
void dac_init(void) {
    // Configure A3 to analog mode (11)
    RCC->AHB2ENR |= (RCC_AHB2ENR_GPIOAEN);
    GPIOA->MODER |= (0b11 << GPIO_MODER_MODE3_Pos);
    
    // TODO: Finish
}

/* Writes analog value to pin A3 */
void dac_write(uint32_t data) {
    // TODO: Finish
}