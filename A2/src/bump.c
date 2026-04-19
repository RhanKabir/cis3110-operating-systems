#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "bump.h"

#define MEMORY_SIZE 4096


// do not remove or modify this function
// cur - pointer to the next available free blockf
// size - size of the memory array 
void mmap(size_t cur, size_t size) {
    size_t free_space = size - cur;

    printf("\n");

    if (cur > 0) {
        printf("%5d +---------------+\n", 0);
        printf("       | USED          |\n");
        printf("       | %-10zu B |\n", cur);
    }

    if (free_space > 0) {
        printf("%5zu +---------------+ <-- cur\n", cur);
        printf("       | FREE          |\n");
        printf("       | %-10zu B |\n", free_space);
    }

    printf("%5zu +---------------+\n", size);

    printf("\n");
    printf("Summary: %zu used, %zu free\n", cur, free_space);
    printf("\n");
}


int main(int argc, char *argv[]) {
    if (argc < 2) {
        printf("Usage: %s <input.txt>\n", argv[0]);
        return 1;
    }

// your solution goes here
size_t temp;
size_t cur = 0;
size_t n;
size_t size = MEMORY_SIZE;
char command[20];

FILE *fp = fopen(argv[1], "r");

while(fscanf(fp, "%s", command) == 1){
    if(strcmp(command, "alloc") == 0){
        fscanf(fp, "%zu", &n);

        temp = bumpalloc(cur, n);

        if(temp != (size_t)-1){
            cur = temp;
            printf("alloc %zu: OK ptr=%zu\n", n, cur);
        }
        else{
            printf("alloc %zu: FAILED ptr=%zu\n", n, cur);
        }
    }
    else if(strcmp(command, "dealloc") == 0){
        cur = 0;
        printf("dealloc: OK\n");
    }
    else if(strcmp(command, "mmap") == 0){
        mmap(cur, size);
    }

}

fclose(fp);

    return 0;
}