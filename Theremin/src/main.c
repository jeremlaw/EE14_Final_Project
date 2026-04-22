#include <stdio.h>
#include "serial.h"
#include "analog.h"

int main(void)
{
    host_serial_init();
    ADC_Init();
    uint32_t v1, v2;
    while (1) {
        v2 = ADC_2Ch_Read(&v1);
        printf("%ld    %ld\n", v1, v2);
    }
}
