#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>
#include "freelist.h"

#define MEMORY_SIZE  65535
#define NULL16 UINT16_MAX

// DO NOT REMOVE OR MODIFY THIS FUNCTION
// memory points to the beginning of the memory array
void freelist_mmap(uint8_t *memory) {
    printf("\n");
    
    
    uint16_t cur = 0;
    uint16_t block_num = 0;
    uint16_t total_used = 0;
    uint16_t total_free = 0;
    
    // header has 4 short ints
    const uint16_t header_size = 4 * sizeof(uint16_t);
    
    uint16_t MEM_MAX = UINT16_MAX;

    while (cur != MEM_MAX) {
        // header contains these values 
        // in this order
        uint16_t *header = (uint16_t *)(memory + cur);
        uint16_t prev = header[0];
        uint16_t next = header[1];
        uint16_t size = header[2];
        uint16_t used = header[3];
        
        if (used) {
            total_used += size;
        } else {
            total_free += size;
        }
        
        printf("%5u +--------------------+\n", cur);
        printf("      | Block %-3d %-8s |\n", block_num, used ? "[USED]" : "[FREE]");
        printf("      | header:  %-10u |\n", header_size);
        printf("      | data:  %-10u |\n", size - header_size);
        
        if (prev == MEM_MAX) {
            printf("      | prev:  NULL        |\n");
        } else {
            printf("      | prev:  %-10u |\n", prev);
        }
        
        if (next == MEM_MAX) {
            printf("      | next:  NULL        |\n");
        } else {
            printf("      | next:  %-10u |\n", next);
        }

        if (next == MEM_MAX) {
            break;
        }
        
        cur = next;
        block_num++;
    }
    
    printf("%5u +--------------------+\n", MEMORY_SIZE);
    printf("\n");
    printf("Summary: %d blocks, %u used, %u free\n", block_num + 1, total_used, total_free);
    printf("\n");
}


//DO NOT REMOVE OR MODIFY THIS FUNCTION
void usage() {
    printf("Usage: freelist [options] <input.txt>\n");
    printf("\n");
    printf("Options:\n");
    printf("  -f     first-fit allocation strategy (default)\n");
    printf("  -b     best-fit allocation strategy\n");
    printf("  -w     worst-fit allocation strategy\n");
    printf("  -h     Show this help\n");
    printf("\n");
    printf("Commands in input file:\n");
    printf("  alloc <size>       allocate block of given size\n");
    printf("  dealloc <id>          free block by allocation id\n");
    printf("  mmap               show memory map\n");
}

int main(int argc, char *argv[]) {

    char strategy = 'f';
    char *filename = NULL;
    char buf[20];

    if (argc == 2) {
        filename = argv[1];
        printf("Strategy: first-fit\n");
    }

    else if (argc == 3) {
        if(strcmp(argv[1], "-f") == 0){
            strategy = 'f';
            printf("Strategy: first-fit\n");
        }
        else if(strcmp(argv[1], "-b") == 0){
            strategy = 'b';
            printf("Strategy: best-fit\n");
        }
        else if(strcmp(argv[1], "-w") == 0){
            strategy = 'w';
            printf("Strategy: worst-fit\n");
        }
        else{
            printf("Invalid arguments\n");
            usage();
            return 1;
        }

        filename = argv[2];
    }

    FILE *fp = fopen(filename, "r");
    if(!fp){
        perror("fopen");
        return 1;
    }

    uint8_t memory[MEMORY_SIZE];

    int size;
    int print_size;

    int alloc_table[1000];
    int alloc_count = 0;

    int dealloc;

    for(int i = 0; i < 1000; i++){
        alloc_table[i] = -1;
    }

    header_init(memory);

    while(fscanf(fp, "%s", buf) == 1){
        if(strcmp(buf, "alloc") == 0){
            fscanf(fp, "%d", &size);

            print_size = size;

            if (size < 8) size = 8;

            while (size % 8 != 0) {
                size++;
            }

            uint16_t cur = 0;
            uint16_t chosen = NULL16;
            uint16_t chosen_size = 0;

            if(strategy == 'b'){
                chosen_size = MEMORY_SIZE;
            }

            const uint16_t header_size = 4 * sizeof(uint16_t);

            uint16_t needed = (uint16_t)size + header_size;

            while(cur != NULL16){
                uint16_t *header = (uint16_t *)(memory + cur);
                uint16_t prev = header[0];
                uint16_t next = header[1];
                uint16_t block_size = header[2];
                uint16_t used = header[3];

                if(used == 0 && block_size >= needed){

                    if(strategy == 'f'){
                        chosen = cur;
                        break;
                    }
                    else if(strategy == 'b'){
                        if(chosen == NULL16 || block_size < chosen_size){
                            chosen = cur;
                            chosen_size = block_size;
                        }
                    }
                    else if(strategy == 'w'){
                        if(chosen == NULL16 || block_size > chosen_size){
                            chosen = cur;
                            chosen_size = block_size;
                        }
                    }
                }

                cur = next;
            }

            if(chosen == NULL16){
                printf("alloc %d: FAILED\n", print_size);
                continue;
            }


            uint16_t *header = (uint16_t *)(memory + chosen);
            uint16_t prev = header[0];
            uint16_t next = header[1];
            uint16_t block_size = header[2];
            uint16_t used = header[3];    

            uint16_t remaining = block_size - needed;

            if(remaining >= header_size + 8){

            uint16_t old_next = header[1];
            uint16_t new_addr = chosen + needed;

            uint16_t *header1 = (uint16_t *)(memory + new_addr);
            header1[0] = chosen;
            header1[1] = old_next;
            header1[2] = remaining;
            header1[3] = 0;

            if(old_next != NULL16){
                uint16_t *old_next_header = (uint16_t *)(memory + old_next);
                old_next_header[0] = new_addr;
            }

            header[1] = new_addr;
            header[2] = needed;

            }

            header[3] = 1;
            alloc_table[alloc_count] = chosen;

            printf("alloc %d: OK id=%d data_ptr=%d\n", print_size, alloc_count, chosen + header_size);

            alloc_count++;
        } 

        else if(strcmp(buf, "dealloc") == 0){
            fscanf(fp, "%d", &dealloc);

            if(dealloc < 0 ||dealloc >= alloc_count || alloc_table[dealloc] == -1){
                printf("dealloc %d: FAILED\n", dealloc);
                continue;
            }

            uint16_t data_offs = alloc_table[dealloc];

            uint16_t *dealloc_header = (uint16_t *)(memory + data_offs);
            dealloc_header[3] = 0;

            uint16_t next_offs = dealloc_header[1];

            if(next_offs != NULL16){
                uint16_t *dealloc_next = (uint16_t *)(memory + next_offs);
                if(dealloc_next[3] == 0){
                    dealloc_header[2] += dealloc_next[2];
                    dealloc_header[1] = dealloc_next[1];

                    if(dealloc_header[1] != NULL16){
                        uint16_t *after = (uint16_t *)(memory + dealloc_header[1]);
                        after[0] = data_offs;
                    }
                }

            }

            uint16_t prev_offs = dealloc_header[0];

            if(prev_offs != NULL16){
                uint16_t *dealloc_prev = (uint16_t *)(memory + prev_offs);
                if(dealloc_prev[3] == 0){
                    dealloc_prev[2] += dealloc_header[2];
                    dealloc_prev[1] = dealloc_header[1];

                    if(dealloc_prev[1] != NULL16){
                        uint16_t *after = (uint16_t *)(memory + dealloc_header[1]);
                        after[0] = prev_offs;
                    }
                }
            }

            alloc_table[dealloc] = -1;

            printf("dealloc %d: OK\n", dealloc);

        }

        else if(strcmp(buf, "mmap") == 0){
             freelist_mmap(memory);
        }

    }

    return 0;
}