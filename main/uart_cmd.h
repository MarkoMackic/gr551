#ifndef GR551_CMD
#define GR551_CMD

#include <esp_err.h>
#include <stdint.h>

typedef esp_err_t(*uart_cmd_handler)(uint8_t uart_num);

esp_err_t register_uart_handler(uint8_t cmd_byte, uart_cmd_handler handler);

#endif
