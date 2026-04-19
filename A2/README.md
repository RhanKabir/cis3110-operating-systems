# CIS*3110 A2 Memory allocation



### Full Name: Rihan Kabir
### Student id: 1344481


## Overview

This project implements two memory allocation strategies using a simulated memory array.

    - Bump allocator
    - Free-list allocator with 3 block selection strategies:
        1. First-fit (default)
        2. Best-fit
        3. Worst-fit

# Bump Allocator

The bump allocator maintains a pointer to the next free location in memory and allocates memory sequentially.

Allocation:

 - Memory is allocated by advancing the pointer.
 - Deallocation is not supported.
 - If insufficient memory remains, allocation fails. 

# Free List Allocator

The free-list allocator maintains a linked list of memory blocks and supports both allocation and deallocation.
Memory is represented as a byte array of 65536 bytes. Each block in memory contains a header followed by the data region.
The header has four uint16_t fields:

1. prev – offset of the previous block
2. next – offset of the next block
3. size – total size of the block (header + data)
4. used – allocation flag (1 = used, 0 = free)

Allocation:

1. The requested size is aligned to 8 bytes.
2. The total required size is calculated with: needed = aligned_size + header_size
3. The list is traversed to find a free block based on the selected strategy:
   - First-fit: Choose the first block large enough.
   - Best-fit: Choose the smallest block large enough.
   - Worst-fit: Choose the largest block large enough.
4. If the selected block is larger than required, it is split into:
   - The allocated block
   - A remaining free block 

   Pointers to next and prev are updated accordingly.
   
   Splitting only occurs if the remainder is large enough to hold header_size + minimum_data_size where minimum_data_size = 8

# Deallocation

When a block is freed:
 
1. The block is marked as unused through the header.
2. The allocator merges with the next or previous block if they are free.





## Installation


This project uses the provided Makefile.

To compile the project on Linux, run with

```bash
make
```

This will generate two executables:

1. bump
2. freelist

To remove compiled files:

```bash
make clean
```

## Usage

Run the program as follows:

```bash
./bump <input.txt>
./freelist [strategy_flag] <input.txt>
```
Strategy Flags:

- f → first-fit (default)
- b → best-fit
- w → worst-fit

# Input File Format

The input file contains commands:

```bash
alloc <size>
dealloc <id>
mmap
```

```bash
alloc <size>
```
Allocates a block of the given size.
Output format:
```bash
alloc <size>: OK id=<id> data_ptr=<offset>
```
or
```bash
alloc <size>: FAILED
```
id is the allocation identifier.
data_ptr is the offset where usable data begins.

```bash
dealloc <id>
```
Frees the block with the given allocation ID.

```bash
mmap
```
Prints the current memory map.

# Example

Example input file:

```bash
alloc 100
alloc 200
dealloc 0
alloc 50
mmap
```

Example execution:

```bash
./freelist -b example.txt
```

This runs the allocator using the best-fit strategy.

# Assumptions

- All allocations are aligned to 8 bytes.
- Memory size is fixed.
- Offsets are used instead of raw pointers.
- Splitting only occurs when the remaining space is large enough for a valid block.
