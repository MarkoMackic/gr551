#include <helpers.h>

uint32_t from_uint8t_le_arr_ptr(uint8_t* ptr) {
    return (*(ptr + 3) << 24) | (*(ptr + 2) << 16) | (*(ptr + 1) << 8) | *ptr; 
}

