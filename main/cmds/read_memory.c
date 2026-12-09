#include <uart_cmd.h>
#include <helpers.h>



esp_err_t read_memory(uint8_t port){
    uint8_t uint32_t_conv_bytes[4] = {0};
    uint8_t buffer[1024] = {0};
    
    // read adresses, write data back 
    assert(uart_read_bytes(port, uint32_t_conv_bytes, 4, pdMS_TO_TICKS(100)) == 4);
    uint32_t first_addr = from_uint8t_le_arr_ptr(uint32_t_conv_bytes);
    assert(uart_read_bytes(port, uint32_t_conv_bytes, 4, pdMS_TO_TICKS(100)) == 4);
    uint32_t length = from_uint8t_le_arr_ptr(uint32_t_conv_bytes);

    while(length) {
        // is this right? 
        int send_size = MIN(1024, length);
        ESP_ERROR_CHECK(swd_read_memory(first_addr, buffer, send_size));
        assert(uart_write_bytes(port, buffer, send_size) == send_size);
        ESP_ERROR_CHECK(uart_wait_tx_done(port, pdMS_TO_TICKS(100)));
        length-=send_size;
        first_addr+=send_size;
    }
    return ESP_OK;
}


__attribute__((constructor)) static void register_uart_cmd(void) { 
    register_uart_handler(CMD_READ_MEM, read_memory);   
}
