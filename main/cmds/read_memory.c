#include <uart_cmd.h>
#include <helpers.h>



esp_err_t read_memory(uint8_t port){
    uint8_t addresses[8] = {0};
    uint8_t buffer[1024] = {0};
    
    // read adresses, write data back 
    assert(uart_read_bytes(port, addresses, 8, pdMS_TO_TICKS(100)) == 8);
    uint32_t first_addr = from_uint8t_le_arr_ptr(addresses);
    uint32_t second_addr = from_uint8t_le_arr_ptr(addresses + 4);
    while(first_addr < second_addr) {
        // is this right? 
        int send_size = second_addr - first_addr >= 1024 ? 1024 : second_addr - first_addr + 1;
        ESP_ERROR_CHECK(swd_read_memory(first_addr, buffer, send_size));
        assert(uart_write_bytes(port, buffer, send_size) == send_size);
        ESP_ERROR_CHECK(uart_wait_tx_done(port, pdMS_TO_TICKS(100)));
        first_addr += send_size;
    }
    return ESP_OK;
}


__attribute__((constructor)) static void register_uart_cmd(void) { 
    register_uart_handler(0, read_memory);   
}
