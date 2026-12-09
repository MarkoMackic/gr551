#include <uart_cmd.h>
#include <helpers.h>

esp_err_t wait_halted(uint8_t port){
    uint8_t halted_ok[1] = {swd_wait_until_halted() == ESP_OK};
    assert(uart_write_bytes(port, halted_ok, 1) == 1);
    return ESP_OK;
}


__attribute__((constructor)) static void register_uart_cmd(void) { 
    register_uart_handler(CMD_WAIT_HALT, wait_halted);   
}
