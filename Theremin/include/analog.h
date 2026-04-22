#ifndef ANALOG_H
#define ANALOG_H

#include <stdint.h>

void ADC_Init(void);
uint32_t ADC_2Ch_Read(uint32_t *v1);

#endif