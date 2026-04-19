#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>

typedef struct Processes{
    int pid;
    int arrival_time;
    int burst_time;
    int remaining_time;
    int q_left;
    int first_ran;
    int completion_time;
    
    bool added_to_queue;
    struct Processes *next;
}Processes;

typedef struct Queue{
    Processes *front;
    Processes *rear;
}Queue;

void init_queue(Queue *q){
    q->front = NULL;
    q->rear = NULL;
}

bool isempty(Queue *q){
    if(q->front == NULL){
        return true;
    }
    return false;
}

void enqueue(Queue *q, Processes *p){
    p->next = NULL;
    if(isempty(q)){
        q->front = p;
        q->rear = p;
    }
    else{
        q->rear->next = p;
        q->rear = p;
    }
}

Processes *dequeue(Queue *q){
    Processes *temp = q->front;
    q->front = q->front->next;

    if (q->front == NULL)
        q->rear = NULL;

    return temp;


}

int main(int argc, char *argv[]){

    FILE *fptr;
    fptr = fopen(argv[1], "r");

    if(fptr == NULL){
        printf("failed to open file");
        return 0;
    }

    int count = 0;
    Processes *process = NULL;
    int arrival, burst;
    char buffer[100];
    int quantum = 10; 
    int context_switch = 0;

    if(argc >= 3){
        quantum = atoi(argv[2]);
    }
    if(quantum <= 0){
        exit(EXIT_FAILURE);
    }

    if(argc >= 4){
        context_switch = atoi(argv[3]);
    }
    if(context_switch < 0){
        exit(EXIT_FAILURE);
    }


    while(fgets(buffer, sizeof(buffer), fptr)){
        sscanf(buffer, "%d,%d", &arrival, &burst);

        process = realloc(process, (count + 1) * sizeof(Processes));

        process[count].pid = count;
        process[count].arrival_time = arrival;
        process[count].burst_time = burst;
        process[count].remaining_time = burst;
        process[count].q_left = quantum;
        process[count].first_ran = -1;    
        process[count].completion_time = -1; 
        process[count].added_to_queue = false;
        process[count].next = NULL;

        count++;
    }

    if(count == 0){
        return 0;
    }

       fclose(fptr);


       int time = 0;
       int finished = 0;

       Queue rrq;

       init_queue(&rrq);

       int last_pid = -1;
       bool cpu_idle = true;
       int next_arrival = 0;

       while(finished < count){

            while(next_arrival < count && process[next_arrival].arrival_time <= time){
                enqueue(&rrq, &process[next_arrival]);
                process[next_arrival].added_to_queue = true;
                next_arrival++;
            }

        if(isempty(&rrq)){
            time++;
            cpu_idle = true;
            continue;
        }

        Processes *running = dequeue(&rrq);

        if(context_switch != 0 && last_pid != -1 && cpu_idle == false && last_pid != running->pid){
            for(int i = 0; i < context_switch; i++){
                time++;
                
                while(next_arrival < count && process[next_arrival].arrival_time <= time){
                    enqueue(&rrq, &process[next_arrival]);
                    process[next_arrival].added_to_queue = true;
                    next_arrival++;
                }   

            }
        }

        cpu_idle = false;
        last_pid = running->pid;


        if(running->first_ran == -1){
            running->first_ran = time;
        }

            while(running->q_left > 0 && running->remaining_time > 0){
                running->q_left--;
                running->remaining_time--;
                time++;

                while(next_arrival < count && process[next_arrival].arrival_time <= time){
                    enqueue(&rrq, &process[next_arrival]);
                    process[next_arrival].added_to_queue = true;
                    next_arrival++;
                }

            }

            if(running->q_left == 0 && running->remaining_time != 0){
                running->q_left = quantum;
                enqueue(&rrq, running);
            }

            else if(running->remaining_time == 0){
                running->completion_time = time;
                finished++;
            }


        }

        double avg_turnaround_time = 0;
        double avg_waiting_time = 0;
        double avg_response_time = 0;

        for(int i = 0; i < count; i++){

            avg_turnaround_time = avg_turnaround_time + (process[i].completion_time - process[i].arrival_time);
            avg_response_time = avg_response_time + (process[i].first_ran - process[i].arrival_time);

        }

        for(int i = 0; i < count; i++){

            avg_waiting_time += (process[i].completion_time - process[i].arrival_time) - process[i].burst_time;

        }

        avg_turnaround_time = avg_turnaround_time / (double)count;
        avg_response_time = avg_response_time / (double)count;
        avg_waiting_time = avg_waiting_time / (double)count;

        printf("%.2f %.2f %.2f\n", avg_turnaround_time, avg_waiting_time, avg_response_time);

        
}





