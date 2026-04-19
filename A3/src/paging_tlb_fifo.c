#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <unistd.h>
#include <getopt.h>
#include <string.h>
#include <math.h>

#define VM_SIZE  (4 * 1024)   // 4KB virtual memory
#define RAM_SIZE (1 * 1024)   // 1KB RAM


static void print_header(unsigned int page_size, int vpages, int frames, int tlb_size)
{
    printf("VM_SIZE\t%uB\n", VM_SIZE);
    printf("RAM_SIZE\t%uB\n", RAM_SIZE);
    printf("PAGE_SIZE\t%uB\n", page_size); // substitute your own vars
    printf("NUM_VPAGES\t%u\n", vpages); // substitute your own vars
    printf("NUM_FRAMES\t%u\n", frames); // substitute your own vars
    printf("PAGE_POLICY\tFIFO\n");
    printf("TLB_SIZE\t%u\n", tlb_size);
    printf("TLB_POLICY\tFIFO\n\n");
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
    tlb_entry tlb[tlb_size];

    for(int i = 0; i < tlb_size; i++){
        tlb[i].vpn = -1;
        tlb[i].frame = -1;
    }

    int frame_to_vpn[rpage_count];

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

    print_header(page_size, vpage_count, rpage_count, tlb_size);

    while(fscanf(fp, "%x", &vaddr) == 1){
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
                break;
            }
        }

        if(hit_flag == 0){

            tlb_misses++;

            if(page_table[vpn] != -1){
                frame = page_table[vpn];
            }
            else{
                faults++;
                page_fault = 1;

                if(next_free_frame < rpage_count){
                    frame = next_free_frame;
                    next_free_frame++;
                }
                else{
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
                    break;
                }
            }

            if(!found_empty){
                tlb[tlb_fifo_index].vpn = vpn;
                tlb[tlb_fifo_index].frame = frame;
                tlb_fifo_index = (tlb_fifo_index + 1) % tlb_size;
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
