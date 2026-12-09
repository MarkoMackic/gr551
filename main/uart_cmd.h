#ifndef GR551_CMD
#define GR551_CMD

#include <esp_err.h>
#include <stdint.h>

#define CMD_READ_MEM 0x00
#define CMD_READ_REG 0x01
#define CMD_WRITE_MEM 0x02
#define CMD_WRITE_REG 0x03
#define CMD_HALT 0x04
#define CMD_RUN 0x05
#define CMD_WAIT_HALT 0x06


typedef esp_err_t(*uart_cmd_handler)(uint8_t uart_num);

esp_err_t register_uart_handler(uint8_t cmd_byte, uart_cmd_handler handler);

#endif
