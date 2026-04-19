# CIS\*3110 A3 Paging and cache replacement

### Full Name: Rihan Kabir
### Student id: 1344481  

## Overview

This project simulates a virtual memory system with paging and a Translation Lookaside Buffer (TLB). 
The program reads virtual addresses and translates them into physical addresses.

A page table is used to translate the virtual addresses into physical frames and a TLB is used as a 
cache to speed up the address translations.

For each access:

1. The virtual address is split into a virtual page number and an offset
2. The TLB is checked:
   - if found, it is a TLB hit and is used directly  
   - if missing, it is a TLB miss and the page table is checked
3. If it is not in the page table, a page fault occurs and a frame must be allocated or replaced 
4. The TLB is updated

Three replacement policies for TLB replacement and page table replacement:

FIFO: replace the oldest entry

LRU: Tracks the last time each frame or TLB entry was used and replaces the least recently used one.

MIN: Looks ahead and replaces the page that will not be used for the longest time in the future.

## Installation

This project uses the provided Makefile.
To compile the project on Linux, run with

```bash
make
```

To remove compiled files:

```bash
make clean
```

## Usage

Run the program as follows:

```bash
./paging [-p page_size] [-t tlb_size] [-s strategy] input_file
```

-p page_size
Sets the page size in bytes (must be a power of 2), Default is 128.

-t tlb_size
Sets the number of entries in the TLB, Default is 4.

-s strategy
Replacement strategy: FIFO, LRU, or MIN, Default is FIFO.

input_file
A file containing virtual addresses in hexadecimal format

Example Output:

```bash
VM_SIZE	4096B
RAM_SIZE	1024B
PAGE_SIZE	128B
NUM_VPAGES	32
NUM_FRAMES	8
PAGE_POLICY	MIN
TLB_SIZE	4
TLB_POLICY	MIN

     0  [vaddr] 0x0000	-x->	[paddr] 0x0000
     1  [vaddr] 0x01FF	-x->	[paddr] 0x00FF
     2  [vaddr] 0x0400	-x->	[paddr] 0x0100
     3  [vaddr] 0x05FF	-x->	[paddr] 0x01FF
     4  [vaddr] 0x0800	-x->	[paddr] 0x0200
     5  [vaddr] 0x09FF	-x->	[paddr] 0x02FF
     6  [vaddr] 0x0C00	-x->	[paddr] 0x0300
     7  [vaddr] 0x0DFF	-x->	[paddr] 0x03FF

Total accesses : 8
Page faults    : 8
Fault rate     : 100.00%
TLB hits       : 0
TLB misses     : 8
TLB hit rate   : 0.00%
```

Symbols:

-x-> page fault

===> TLB hit

---> TLB miss but page found in memory

XXXX invalid virtual address

# Example Usage

Run with LRU, page size 128, TLB size 4:

```bash
./paging_tlb -p 128 -t 4 -s LRU inputs/input1.txt
```
```bash
VM_SIZE 4096B
RAM_SIZE        1024B
PAGE_SIZE       128B
NUM_VPAGES      32
NUM_FRAMES      8
PAGE_POLICY     LRU
TLB_SIZE        4
TLB_POLICY      LRU

     0  [vaddr] 0x0000  -x->    [paddr] 0x0000
     1  [vaddr] 0x0080  -x->    [paddr] 0x0080
     2  [vaddr] 0x0400  -x->    [paddr] 0x0100
     3  [vaddr] 0x0480  -x->    [paddr] 0x0180
     4  [vaddr] 0x0800  -x->    [paddr] 0x0200
     5  [vaddr] 0x0880  -x->    [paddr] 0x0280
     6  [vaddr] 0x0C00  -x->    [paddr] 0x0300
     7  [vaddr] 0x0C80  -x->    [paddr] 0x0380

Total accesses : 8
Page faults    : 8
Fault rate     : 100.00%
TLB hits       : 0
TLB misses     : 8
TLB hit rate   : 0.00%
```

Run with FIFO, page size 128, TLB size 4:

```bash
./paging_tlb -p 128 -t 4 -s LRU inputs/input1.txt
```
```bash
VM_SIZE	4096B
RAM_SIZE	1024B
PAGE_SIZE	128B
NUM_VPAGES	32
NUM_FRAMES	8
PAGE_POLICY	FIFO
TLB_SIZE	4
TLB_POLICY	FIFO

     0  [vaddr] 0x0ABA	-x->	[paddr] 0x003A
     1  [vaddr] 0x0A37	-x->	[paddr] 0x00B7
     2  [vaddr] 0x009E	-x->	[paddr] 0x011E
     3  [vaddr] 0x0C85	-x->	[paddr] 0x0185
     4  [vaddr] 0x0DA7	-x->	[paddr] 0x0227
     5  [vaddr] 0x0C79	-x->	[paddr] 0x02F9
     6  [vaddr] 0x0999	-x->	[paddr] 0x0319
     7  [vaddr] 0x08C7	-x->	[paddr] 0x03C7
     8  [vaddr] 0x0AE9	--->	[paddr] 0x0069
     9  [vaddr] 0x038E	-x->	[paddr] 0x000E

Total accesses : 10
Page faults    : 9
Fault rate     : 90.00%
TLB hits       : 0
TLB misses     : 10
TLB hit rate   : 0.00%
```

Notes:

Page size must be a power of 2

Input must be valid hexadecimal addresses

MIN requires storing all addresses to look ahead

TLB and page replacement use the same strategy