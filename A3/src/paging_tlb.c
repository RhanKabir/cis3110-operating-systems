#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <unistd.h>
#include <getopt.h>
#include <string.h>
#include <math.h>

#define VM_SIZE  (4 * 1024)   // 4KB virtual memory
#define RAM_SIZE (1 * 1024)   // 1KB RAM
#define MAX 10000


static void print_header(unsigned int page_size, int vpages, int frames, int tlb_size, char *strategy)
{
    printf("VM_SIZE\t%uB\n", VM_SIZE);
    printf("RAM_SIZE\t%uB\n", RAM_SIZE);
    printf("PAGE_SIZE\t%uB\n", page_size); // substitute your own vars
    printf("NUM_VPAGES\t%u\n", vpages); // substitute your own vars
    printf("NUM_FRAMES\t%u\n", frames); // substitute your own vars
    printf("PAGE_POLICY\t%s\n", strategy);
    printf("TLB_SIZE\t%u\n", tlb_size);
    printf("TLB_POLICY\t%s\n\n", strategy);
}

typedef struct{
    int vpn;
    int frame;
}tlb_entry;

int main(int argc, char *argv[])
{
    // default page size
    unsigned int page_size = 128;
    int tlb_size = 4;
    char strategy[10] = "FIFO";
    const char *input_file = NULL;
    unsigned int vaddr;
    
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-p") == 0) {
            page_size = atoi(argv[i+1]);
            i++;
        } 
        else if (strcmp(argv[i], "-t") == 0) {
            tlb_size = atoi(argv[i+1]);
            i++;
        }
        else if (strcmp(argv[i], "-s") == 0) {
            strcpy(strategy, argv[i+1]);
            i++;
        } 
        else {
            input_file = argv[i];
        }
    }
    
    int vpage_count = VM_SIZE/page_size;
    int rpage_count = RAM_SIZE/page_size;
    int next_free_frame = 0;
    int fifo_index = 0;
    int tlb_fifo_index = 0;

    unsigned long faults = 0;
    unsigned long accesses = 0;
    unsigned long total_reads = 0;
    int tlb_hits = 0;
    int tlb_misses = 0;

    int page_table[vpage_count];
    int tlb_last_used[tlb_size];
    tlb_entry tlb[tlb_size];

    for(int i = 0; i < tlb_size; i++){
        tlb[i].vpn = -1;
        tlb[i].frame = -1;
        tlb_last_used[i] = 0;
    }

    int frame_to_vpn[rpage_count];
    int last_used[rpage_count];
    int time = 0;

    for(int i = 0; i < vpage_count; i++){
        page_table[i] = -1;
    }

    int offs_bits = 0;
    int tmp = page_size;
    while(tmp > 1){
        tmp = tmp/2;
        offs_bits++;
    }
    // int vpn_bits = log2(VM_SIZE) - offs_bits;

    int offset_mask = (1 << offs_bits) - 1;

    FILE *fp = fopen(input_file, "r");

    print_header(page_size, vpage_count, rpage_count, tlb_size, strategy);

    int count = 0;
    int addresses[MAX];

    while(fscanf(fp, "%x", &vaddr) == 1){
        addresses[count++] = vaddr;
    }

    for(int i = 0; i < count; i++){
        vaddr = addresses[i];

        int vpn = vaddr >> offs_bits;
        int offset = vaddr & offset_mask;

        if(vpn >= vpage_count){
            printf("%6lu  [vaddr] 0x%04X\tXXXX\tInvalid vaddr\n", total_reads, vaddr);
            total_reads++;
            continue;
        }

        accesses++;
        total_reads++;

        int frame;
        int page_fault = 0;
        int hit_flag = 0;

        for(int i = 0; i < tlb_size; i++){
            if(tlb[i].vpn == vpn){
                tlb_hits++;
                frame = tlb[i].frame;
                hit_flag = 1;
                time++;
                last_used[frame] = time;
                tlb_last_used[i] = time;
                break;
            }
        }

        if(hit_flag == 0){

            tlb_misses++;

            if(page_table[vpn] != -1){
                frame = page_table[vpn];
                time++;
                last_used[frame] = time;
            }
            else{
                faults++;
                page_fault = 1;

                if(next_free_frame < rpage_count){
                    frame = next_free_frame;
                    next_free_frame++;

                    time++;
                    last_used[frame] = time;
                }
                else{
                    if(strcmp(strategy, "FIFO") == 0){
                        frame = fifo_index;
                        int evicted_vpn = frame_to_vpn[frame];
                        page_table[evicted_vpn] = -1;
                        fifo_index = (fifo_index + 1) % rpage_count;

                        for(int i = 0; i < tlb_size; i++){
                            if(tlb[i].vpn == evicted_vpn){
                                tlb[i].vpn = -1;
                                tlb[i].frame = -1;
                            }
                        }

                        time++;
                        last_used[frame] = time;
                    }
                    else if(strcmp(strategy, "LRU") == 0){
                        int lru_frame = 0;
                        int min_time = last_used[0];

                        for(int i = 1; i < rpage_count; i++){
                            if(last_used[i] < min_time){
                                min_time = last_used[i];
                                lru_frame = i;
                            }
                        }

                        frame = lru_frame;  
                        
                        int evicted_vpn = frame_to_vpn[frame];
                        page_table[evicted_vpn] = -1;

                        for(int i = 0; i < tlb_size; i++){
                            if(tlb[i].vpn == evicted_vpn){
                                tlb[i].vpn = -1;
                                tlb[i].frame = -1;
                            }
                        }

                        time++;
                        last_used[frame] = time;
                    }
                    else if(strcmp(strategy, "MIN") == 0){
                        int curr_index = i;
                        int furthest_index = -1;
                        int min_frame = 0;

                        for(int j = 0; j < rpage_count; j++){
                            int next_use = -1;  
                            int vpn_from_frame = frame_to_vpn[j];

                            for(int k = curr_index + 1; k < count; k++){
                                int curr_vpn = addresses[k] >> offs_bits;

                                if(vpn_from_frame == curr_vpn){
                                    next_use = k;
                                    break;
                                }
                            }

                            if(next_use == -1){
                                min_frame = j;
                                break;
                            }

                            if(next_use > furthest_index){
                                furthest_index = next_use;
                                min_frame = j;
                            }
                        }

                        int evicted_vpn = frame_to_vpn[min_frame];
                        page_table[evicted_vpn] = -1;

                        
                        for(int i = 0; i < tlb_size; i++){
                            if(tlb[i].vpn == evicted_vpn){
                                tlb[i].vpn = -1;
                                tlb[i].frame = -1;
                            }
                        }

                        frame = min_frame;
                        time++;
                        last_used[frame] = time;
                    }
                }

                frame_to_vpn[frame] = vpn;
                page_table[vpn] = frame;
            }

            int found_empty = 0;

            for(int i = 0; i < tlb_size; i++){
                if(tlb[i].vpn == -1){
                    found_empty = 1;
                    tlb[i].vpn = vpn;
                    tlb[i].frame = frame;
                    tlb_last_used[i] = time;
                    break;
                }
            }

            if(!found_empty){
                if(strcmp(strategy, "FIFO") == 0){
                    tlb[tlb_fifo_index].vpn = vpn;
                    tlb[tlb_fifo_index].frame = frame;
                    tlb_fifo_index = (tlb_fifo_index + 1) % tlb_size;
                }
                else if(strcmp(strategy, "LRU") == 0){
                    int tlb_min = tlb_last_used[0];
                    int lru_index = 0;

                    for(int i = 1; i < tlb_size; i++){
                        if(tlb_last_used[i] < tlb_min){
                            tlb_min = tlb_last_used[i];
                            lru_index = i;
                        }
                    }

                    tlb[lru_index].vpn = vpn;
                    tlb[lru_index].frame = frame;

                    time++;
                    tlb_last_used[lru_index] = time;
                }
                else if(strcmp(strategy, "MIN") == 0){
                    int curr_index = i;
                    int tlb_furthest_index = -1;
                    int tlb_min_frame = 0;

                    for(int j = 0; j < tlb_size; j++){
                        int tlb_next_use = -1;
                        for(int k = curr_index + 1; k < count; k++){
                            int curr_vpn = addresses[k] >> offs_bits;
                            if(tlb[j].vpn == curr_vpn){
                                tlb_next_use = k;
                                break;
                            }
                        }

                        if(tlb_next_use == -1){
                            tlb_min_frame = j;
                            break;
                        }

                        if(tlb_next_use > tlb_furthest_index){
                            tlb_furthest_index = tlb_next_use;
                            tlb_min_frame = j;
                        }
                        
                    }

                        tlb[tlb_min_frame].vpn = vpn;
                        tlb[tlb_min_frame].frame = frame;
                    
                }
            }
        }

        unsigned int paddr = frame * page_size + offset;

        
        if (page_fault) {
            printf("%6lu  [vaddr] 0x%04X\t-x->\t[paddr] 0x%04X\n", total_reads-1, vaddr, paddr);
        }
        else if (hit_flag) {
            printf("%6lu  [vaddr] 0x%04X\t===>\t[paddr] 0x%04X\n", total_reads-1, vaddr, paddr);
        } 
        else {
            printf("%6lu  [vaddr] 0x%04X\t--->\t[paddr] 0x%04X\n", total_reads-1, vaddr, paddr);
        }
    }

    printf("\nTotal accesses : %lu\n", accesses);
    printf("Page faults    : %lu\n", faults);
    if (accesses > 0) {
        double fault_rate = 100.0 * faults / accesses;
        printf("Fault rate     : %.2f%%\n", fault_rate);
    } else {
        printf("Fault rate     : N/A (no accesses)\n");
    }
        printf("TLB hits       : %u\n", tlb_hits);
        printf("TLB misses     : %u\n", tlb_misses);
        
        int total_tlb_accesses = tlb_hits + tlb_misses;

        if(total_tlb_accesses > 0){
            double hit_rate = 100.0 * tlb_hits / total_tlb_accesses;
            printf("TLB hit rate   : %.2f%%\n", hit_rate);
        } else {
            printf("TLB hit rate   : N/A\n");
        }

    return EXIT_SUCCESS;
}
