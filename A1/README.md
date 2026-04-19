# Round Robin CPU Scheduler

## Rihan Kabir
Student ID: 1344481

## Overview

This project implements Round Robin CPU scheduling in C. 
Each process is allowed to run for one quantum before being 
stopped and moved to the back of the queue if it has remaining burst time.

At every unit of CPU time:

1. Newly added process are added to the queue
2. The process executes for one time cycle
3. If the process finishes (remaining burst becomes 0), it is removed from the queue
4. If it runs out of quantum time but still has remaining burst time, it is stopped and 
   moved to the back of the queue

This continues until all the process are complete.

The program then calculates:

Turnaround time = completion time − arrival time
Waiting time = turnaround time − burst time
Response time = first run time − arrival time

The final output prints the average turnaround, waiting, and response times.

## Usage

### Compilation

To build the executable run:

make

To remove compiled files:

make clean

### Running the Program

Basic execution (default values):
./rr input.txt

Default parameters:
quantum = 10
context_switch = 0

To choose a custom quantum:
./rr input.txt 5

To choose both quantum and context switch cost:
./rr input.txt 5 1

Where:
5 is the quantum
1 is the context switch cost

## Example Outputs

input.txt:

0,10
5,20
10,30

Command:

./rr input.txt 5

Output:

35.00 15.00 1.67

With Context Switch

Command:

./rr input.txt 5 1

Output:

41.33 21.33 3.00

 