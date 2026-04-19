# CIS\*3110 A4 Producer-consumer

### Full Name:  Rihan Kabir
### Student id: 1344481  


# Overview

## Problem

This program implements a variant of the producer-consumer concurrency problem and a concurrent queue.
The goal is to process integer values read from a file in parallel while preserving the original input order.

The system consists of three stages and is connected by 2 queues:

 1. Producers read lines and enqueue items into queue A.
 2. Workers dequeue items from queue A, process the values (sleep then multiply by 3), and enqueues the results into queue B.
 3. Consumers dequeue items from Queue B and print results in the original input order

## Concurrent Queue

The concurrent queue used in the program is based on the Michael and Scott concurrent queue implementation from chapter 29.3.
It is implemented as a linked list with a dummy head node, where enqueue operations add nodes to the tail and dequeue operations 
remove nodes from the head.

The queue uses two seperate mutexes to support the concurrent execution:

1. head_lock for dequeue operations

2. tail_lock for enqueue operations

Race conditions are prevented by ensuring that only one thread at a time can modify either the head or tail pointers.

## Producers

The producers read the input file line by line and is protected by a mutex (file_mutex). Each item is assigned a sequence number 
to preserve ordering.

When all producer threads finish reading the file, the last producer inserts done values (items with seq = -1) into Queue A (one per worker)
to signal workers that no more data will arrive.

## Workers

Workers dequeue items from Queue A. Each item is processed by:

1. Sleeping for the specified delay (usleep)

2. Multiplying the value by 3

3. Enqueueing the result into Queue B

Workers terminate when they receive a done value (seq = -1). 
The last worker thread inserts the done values into Queue B to notify consumers that processing is complete.


## Consumers

Consumers dequeue from Queue B and store results in shared arrays which are indexed by sequence number, allowing values to be printed in the original input order. 
shared out_ready array tracks which values are ready. Consumers print values as soon as the next expected sequence number is available (out_next). Ensures ordered 
output while still processing items concurrently.

Consumers terminate when they receive a done value.

## Installation

Uses the provided Makefile.
To compile the project on Linux, run with

```bash
make
```

To remove compiled files:

```bash
make clean
```

# Usage

## Running Program

Run the program with:

```bash
./pipeline <input_file> [P] [W] [C]
```
input_file: 

```bash
<delay_ms> <value>
```

P: # producer threads (default: 2)

W: # worker threads (default: 2)

C: # consumer threads (default: 2)

## Output

Output Format

Prints a sequence of integers, each on its own line:

```bash
<processed_value>
```

The program prints the original input value multiplied by 3,
printed in the same order as the input file.

## Examples

Example 1: 

Input (input1.txt):
```bash
0 5
10 10
15 15
```

Command:
./pipeline input1.txt 2 2 2

Output:
```bash
15
30
45
```

Example 2:

Input (input1.txt):
```bash
0 5
10 10
15 15
```

Command:
./pipeline input1.txt 5 5 5

Output:
```bash
15
30
45
```