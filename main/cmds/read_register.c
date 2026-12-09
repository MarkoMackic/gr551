#include <uart_cmd.h>
#include <helpers.h>

esp_err_t read_register(uint8_t port){

    uint8_t register_num; 
    assert(uart_read_bytes(port, &register_num, 1, pdMS_TO_TICKS(100)) == 1);
    uint32_t register_value;
    ESP_ERROR_CHECK(swd_read_core_register(register_num, &register_value));
    //uint8_t le_buffer[4] = {0};
    //*le_buffer = register_value;
    assert(uart_write_bytes(port, &register_value, 4) == 4);
    return ESP_OK;
}


__attribute__((constructor)) static void register_uart_cmd(void) { 
    register_uart_handler(CMD_READ_REG, read_register);   
}
