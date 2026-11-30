#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <inttypes.h>

#include <esp_log.h>
#include <esp_timer.h>
#include <swd_host.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

void app_main(void)
{
    static const char *TAG = "main";

    if (swd_init_debug(pdMS_TO_TICKS(1000)) != ESP_OK)
    {
        ESP_LOGE(TAG, "SWD initialization failed");
        return;
    }
    if (swd_halt_target() != ESP_OK)
    {
        ESP_LOGE(TAG, "Halt failed");
        swd_off();
        return;
    }

    if (swd_wait_until_halted() != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to halt");
        swd_off();
        return;
    }
    uint32_t idcode = 0;
    if (swd_read_idcode(&idcode) != ESP_OK)
    {
        ESP_LOGE(TAG, "DP IDCODE read failed");
        swd_off();
        return;
    }
    ESP_LOGI(TAG, "DP IDCODE: 0x%08" PRIx32, idcode);

    if (idcode != 0x2ba01477)
    {
        ESP_LOGE(TAG, "Not a matching idcode");
        swd_off();
        return;
    }

    uint32_t flash_start = 0x1070000;
    uint32_t flash_end = 0x107FFFF;
    uint32_t incr = 1024;
    uint8_t *buffer = calloc(incr, sizeof(uint8_t));
    if (buffer == 0)
    {
        ESP_LOGE(TAG, "Not able to alloc");
        swd_off();
        return;
    }
    while (flash_start != flash_end)
    {
        vTaskDelay(pdMS_TO_TICKS(1000));
        ESP_LOGI(TAG, "Reading from 0x%08x", flash_start);
        uint8_t tries = 0;
        while (tries < 5)
        {
            if (swd_read_memory(flash_start, buffer, incr) == ESP_OK)
            {
                ESP_LOG_BUFFER_HEXDUMP(TAG, buffer, incr, ESP_LOG_INFO);
                memset(buffer, 0, incr);
                flash_start += incr;
                break;
            }
            else
            {
                ESP_LOGE(TAG, "FAIL to read 0x%08x", flash_start);
                vTaskDelay(pdMS_TO_TICKS(2000));
                tries++;
            }
        }
        if (tries == 5)
        {
            ESP_LOGE(TAG, "Failed to read memory");
            swd_off();
            return;
        }
    }
}
