#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#define MEMORY_SIZE  65535
#define NULL16 UINT16_MAX

void header_init(uint8_t *memory){
    uint16_t *h = (uint16_t *)(memory + 0);
    
    h[0] = NULL16;        
    h[1] = NULL16;        
    h[2] = MEMORY_SIZE;   
    h[3] = 0;             
}
