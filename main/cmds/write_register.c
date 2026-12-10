#include <uart_cmd.h>
#include <helpers.h>

esp_err_t write_register(uint8_t port){

    uint8_t register_num; 
    uint8_t uint32_t_conv_bytes[4];
    uint32_t register_value;

    assert(uart_read_bytes(port, &register_num, 1, pdMS_TO_TICKS(100)) == 1);
    assert(uart_read_bytes(port, &uint32_t_conv_bytes, 4, pdMS_TO_TICKS(100)) == 4);

    register_value = from_uint8t_le_arr_ptr(uint32_t_conv_bytes);

    ESP_ERROR_CHECK(swd_write_core_register(register_num, register_value));

    return ESP_OK;
}


__attribute__((constructor)) static void register_uart_cmd(void) { 
    register_uart_handler(CMD_WRITE_REG, write_register);   
}
