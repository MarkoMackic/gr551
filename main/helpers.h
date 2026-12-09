#ifndef GR551_HELPERS
#define GR551_HELPERS

#include <stdint.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <assert.h>
#include <driver/uart.h>
#include <esp_err.h>
#include <esp_log.h>
#include <swd_host.h>

#define MAX(a,b) ((a) > (b) ? (a) : (b))
#define MIN(a,b) ((a) < (b) ? (a) : (b))

uint32_t from_uint8t_le_arr_ptr(uint8_t* ptr);

#endif
