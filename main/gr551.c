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

#define UART_NUM UART_NUM_0

void step_instr() {
    ESP_ERROR_CHECK(swd_write_word(DBG_HCSR, DBGKEY | C_DEBUGEN | C_MASKINTS | C_STEP));
    ESP_ERROR_CHECK(swd_wait_until_halted());
}

uint32_t from_uint8t_le_arr_ptr(uint8_t* ptr) {
    return (*(ptr + 3) << 24) | (*(ptr + 2) << 16) | (*(ptr + 1) << 8) | *ptr; 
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

    //ESP_LOGI("main", "If you have seen green light flash for 5 times, connect the debuggr");

    size_t data_avail;
    uint8_t addresses[8];
    uint8_t* buffer = calloc(1024, sizeof(uint8_t));

    while(1) { 
        ESP_ERROR_CHECK(uart_get_buffered_data_len(UART_NUM, &data_avail));
        // we need 2 uint32 values, so 8 bytes
        assert(data_avail <= 8);
        //ESP_LOGI("main", "Serial data avail: %d", data_avail);
     
        if(data_avail == 8) { 
            // read adresses, write data back 
            assert(uart_read_bytes(UART_NUM, addresses, 8, pdMS_TO_TICKS(100)) == 8);
            uint32_t first_addr = from_uint8t_le_arr_ptr(addresses);
            uint32_t second_addr = from_uint8t_le_arr_ptr(addresses + 4);
            while(first_addr < second_addr) {
                // is this right? 
                int send_size = second_addr - first_addr >= 1024 ? 1024 : second_addr - first_addr + 1;
                ESP_ERROR_CHECK(swd_read_memory(first_addr, buffer, send_size));
                assert(uart_write_bytes(UART_NUM, buffer, send_size) == send_size);
                ESP_ERROR_CHECK(uart_wait_tx_done(UART_NUM, pdMS_TO_TICKS(100)));

                first_addr += send_size;
            }
            
            // if we got any commands in meantime , ignore
            ESP_ERROR_CHECK(uart_flush(UART_NUM));
        }

        vTaskDelay(1);

    }

   
}
