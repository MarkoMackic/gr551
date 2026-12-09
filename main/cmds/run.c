#include <uart_cmd.h>
#include <helpers.h>

esp_err_t run(uint8_t port){
    ESP_ERROR_CHECK();
    swd_run_target()
    return ESP_OK;
}


__attribute__((constructor)) static void register_uart_cmd(void) { 
    register_uart_handler(CMD_RUN, run);   
}
