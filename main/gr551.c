#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <inttypes.h>

#include <esp_log.h>
#include <esp_timer.h>
#include <swd_host.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#define MUST_ESPOK(a) if( a != ESP_OK) {\
    ESP_LOGE(TAG, "Fail %s", #a);\
    return;\
};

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

    // green led pin MSIO0, red MSIO1
    uint32_t PIN_MUX = 0xA000E000;
    uint32_t MSIO_CFG_BASE = 0xA000C500;
    // only 4 bits  (for 4 msios)
    uint32_t MSIO_VAL = PIN_MUX + 0x220;
    uint32_t MSIO_PAD_MUX_CTRL = PIN_MUX + 0x294;

    // mux all MISOs to MSIO
    MUST_ESPOK(swd_write_word(MSIO_PAD_MUX_CTRL, 0x77777))
    // enable outputs and input with inital value of 0b1101 since leds are active low, we wanna 
    // flash the green one, also disable 
    uint32_t MSIO_PAD_CFG0 =  MSIO_CFG_BASE + 0x3C;
    uint32_t init_pad0_cfg = 0x0DFF;
    MUST_ESPOK(swd_write_word(MSIO_PAD_CFG0, init_pad0_cfg))

    // set msios digital mode
    uint32_t MSIO_PAD_CFG1 = MSIO_CFG_BASE + 0x40;
    MUST_ESPOK(swd_write_word(MSIO_PAD_CFG1, 0xFF));

    int n = 5;

    while(n--) {
        MUST_ESPOK(swd_write_word(MSIO_PAD_CFG0,init_pad0_cfg | 0xFF << 8))
        vTaskDelay(pdMS_TO_TICKS(1000));
        MUST_ESPOK(swd_write_word(MSIO_PAD_CFG0, init_pad0_cfg))
        vTaskDelay(pdMS_TO_TICKS(1000));
    }

    ESP_LOGI("main", "If you have seen green light flash for 5 times, connect the debuggr");
    
    swd_dispose(0);

    return;
}
