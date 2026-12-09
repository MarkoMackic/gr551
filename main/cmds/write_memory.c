#include <uart_cmd.h>
#include <helpers.h>

static esp_err_t write_memory(uint8_t port){

    uint8_t uint32_t_conv_bytes[4];
    uint8_t buffer[1024] = {0};

    assert(uart_read_bytes(port, uint32_t_conv_bytes, 4, pdMS_TO_TICKS(100)) == 4);
    uint32_t to_address = from_uint8t_le_arr_ptr(uint32_t_conv_bytes);
    assert(uart_read_bytes(port, uint32_t_conv_bytes, 4, pdMS_TO_TICKS(100)) == 4);
    uint32_t length = from_uint8t_le_arr_ptr(uint32_t_conv_bytes);
    
    while(length > 0) {
        uint32_t to_read = MIN(length, 1024);
        assert(uart_read_bytes(port, buffer, to_read, pdMS_TO_TICKS(100)) == to_read);
        ESP_ERROR_CHECK(swd_write_memory(to_address, buffer, to_read ));
        length -= to_read;
        to_address += to_read;
    }

    assert(length == 0);

    return ESP_OK;
}


__attribute__((constructor)) static void register_uart_components(void) { 
    register_uart_handler(CMD_WRITE_MEM, write_memory);   
}
