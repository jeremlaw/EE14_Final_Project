#ifndef SERIAL_H
#define SERIAL_H

#include "stm32l432xx.h"

void host_serial_init(void);
void serial_write(USART_TypeDef *USARTx, const char *buffer, int len);

int _write(int file, char *data, int len) {
    serial_write(USART2, data, len);
    return len;
}

#endif