#define NVIC_Addr (0xe000e000)
#define DBG_Addr (0xe000edf0)

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <inttypes.h>
#include <esp_log.h>
#include <esp_timer.h>
#include <swd_host.h>
#include <debug_cm.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <esp_random.h>
#include <driver/uart.h>
#include <assert.h>
#include <uart_cmd.h>

#define UART_NUM UART_NUM_0

static uart_cmd_handler uart_cmds[255] = {NULL};

esp_err_t register_uart_handler(uint8_t cmd_byte, uart_cmd_handler handler) {
    ESP_LOGI("main", "Registering %d -> %p", cmd_byte, handler);

    if(uart_cmds[cmd_byte] != NULL) {
        return ESP_FAIL;
    }
    uart_cmds[cmd_byte] = handler;
    return ESP_OK;
}

void step_instr() {
    ESP_ERROR_CHECK(swd_write_word(DBG_HCSR, DBGKEY | C_DEBUGEN | C_MASKINTS | C_STEP));
    ESP_ERROR_CHECK(swd_wait_until_halted());
}


void app_main(void)
{
    static const char *TAG = "main";

    // init uart
        
    uart_config_t uart_config = {
        .baud_rate = 115200,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
    };
    // Configure UART parameters
    ESP_ERROR_CHECK(uart_driver_install(UART_NUM, 2048, 0, 0, NULL, 0));
    ESP_ERROR_CHECK(uart_param_config(UART_NUM, &uart_config));
    

    if (swd_init_debug(pdMS_TO_TICKS(5000)) != ESP_OK)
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
    ESP_ERROR_CHECK(swd_write_word(MSIO_PAD_MUX_CTRL, 0x77777));
    // enable outputs and input with inital value of 0b1101 since leds are active low, we wanna 
    // flash the green one, also disable 
    uint32_t MSIO_PAD_CFG0 =  MSIO_CFG_BASE + 0x3C;
    uint32_t init_pad0_cfg = 0x0DFF;
    ESP_ERROR_CHECK(swd_write_word(MSIO_PAD_CFG0, init_pad0_cfg));

    // set msios digital mode
    uint32_t MSIO_PAD_CFG1 = MSIO_CFG_BASE + 0x40;
    ESP_ERROR_CHECK(swd_write_word(MSIO_PAD_CFG1, 0xFF));

    
    int n = 5;

    while(n--) {
        ESP_ERROR_CHECK(swd_write_word(MSIO_PAD_CFG0,init_pad0_cfg | 0xFF << 8));
        vTaskDelay(pdMS_TO_TICKS(100));
        ESP_ERROR_CHECK(swd_write_word(MSIO_PAD_CFG0, init_pad0_cfg));
        vTaskDelay(pdMS_TO_TICKS(100));
    }

    uint32_t current_pc;
    swd_read_core_register(15, &current_pc);
    ESP_LOGI("main", "PC at %x", current_pc);




    //ESP_LOGI("main", "If you have seen green light flash for 5 times, connect the debuggr");

    uint8_t cmd;

    while(1) { 
        // read command 
        int num_read = uart_read_bytes(UART_NUM, &cmd, 1, pdMS_TO_TICKS(100));

        if(num_read != 1) {
            uart_flush(UART_NUM);
            continue;
        }
        
        assert(uart_cmds[cmd] != NULL);

        uart_cmds[cmd](UART_NUM);

        ESP_ERROR_CHECK(uart_wait_tx_done(UART_NUM, pdMS_TO_TICKS(100)));
        // if we got any more commands while this was processing, discard
        uart_flush(UART_NUM);
        
    }
    vTaskDelay(1);

}

   
