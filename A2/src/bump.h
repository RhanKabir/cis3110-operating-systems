#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MEMORY_SIZE 4096

size_t bumpalloc(size_t c, size_t n){
    if(c + n <= MEMORY_SIZE){
        c += n;
        return c;
    }

    return (size_t)-1;
}