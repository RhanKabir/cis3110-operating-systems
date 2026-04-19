#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <assert.h>

// TEMPLATES FOR QUEUES and QUEUE ITEMS                 //
// YOU WILL LIKELY NEED TO MODIFY THIS
// ==================================================== //

// a struct for the items read from the file
typedef struct {
    int delay_s;
    int value;
    int seq;
} Item;

// a struct for the thread-safe queue node
typedef struct __node_t {
    Item             value;
    struct __node_t *next;
} node_t;

// a struct for the concurrent queue
typedef struct __queue_t {
    node_t          *head;
    node_t          *tail;
    pthread_mutex_t  head_lock;
    pthread_mutex_t  tail_lock;
} queue_t;

static queue_t qA;  // queue for producers to pass values to workers
static queue_t qB;  // queue for workers to pass values to consumers
static FILE           *input_file;

// ==================================================== //


// ANY VARIABLE DECLARATIONS/INITIALIZATIONS GO HERE //
// ==================================================== //

static pthread_mutex_t file_mutex  = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t seq_mutex   = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t out_mutex   = PTHREAD_MUTEX_INITIALIZER;
static int             seq_counter = 0;
int *out_values  = NULL;
int *out_ready   = NULL;
int out_cap     = 0;
int out_next    = 0;
int producers_done = 0;
int consumers_done = 0;
int workers_done = 0;

int P_global, W_global, C_global;





// COMPLETE the CONCURRENT QUEUE IMPLEMENTATION BELOW       //
// DO NOT CHANGE THE PROVIDED FUNCTION SIGNATURES       //
// YOU MAY ADD MORE QUEUE FUNCTIONS IF NEEDED           //
// ==================================================== //

// queue initialization
// Used Michael and Scott concurrent queue implementation
void Queue_Init(queue_t *q) {
    // Dummy node — head always points to it, real data is in head->next
    node_t *tmp = malloc(sizeof(node_t));
    tmp->next = NULL;
    q->head = tmp;
    q->tail = tmp;
    pthread_mutex_init(&q->head_lock, NULL);
    pthread_mutex_init(&q->tail_lock, NULL);
}

// queue destruction
void Queue_Destroy(queue_t *q)
{
    node_t *cur = q->head;
    while(cur){
        node_t *next = cur->next;
        free(cur);
        cur = next;
    }
    pthread_mutex_destroy(&q->head_lock);
    pthread_mutex_destroy(&q->tail_lock);
    
    return;
}

// enqueue an item
void Queue_Enqueue(queue_t *q, Item value) {
    node_t *tmp = malloc(sizeof(node_t));
    assert(tmp != NULL);
    tmp->value = value;
    tmp->next = NULL;

    pthread_mutex_lock(&q->tail_lock);
    q->tail->next = tmp;
    q->tail = tmp;
    pthread_mutex_unlock(&q->tail_lock);
}


int Queue_Dequeue(queue_t *q, Item *value) {
    pthread_mutex_lock(&q->head_lock);
    node_t *tmp = q->head;
    node_t *new_head = tmp->next;
    if (new_head == NULL) {
        pthread_mutex_unlock(&q->head_lock);
        return -1; // queue was empty
    }
    *value = new_head->value;
    q->head = new_head;
    pthread_mutex_unlock(&q->head_lock);
    free(tmp);
    return 0;
}
// ==================================================== //

// COMPLETE PRODUCER, WORKER, CONSUMER FUNCTIONS BELOW  //
// DO NOT CHANGE THE PROVIDED FUNCTION SIGNATURES       //
// YOU MAY ADD MORE FUNCTIONS IF NEEDED                 //
// ==================================================== //
// producer threads read the file line by line
// enqueue each read line in qA
// let the workers know when the input is finished
void *producer(void *arg)
{
    int delay, value;
    while(1){
        pthread_mutex_lock(&file_mutex);
        int result = fscanf(input_file, "%d %d", &delay, &value);
        int seq = -1;
        if (result == 2){
             seq = seq_counter++;
        }
        pthread_mutex_unlock(&file_mutex);

        if (result != 2){
            break;
        }

        Item item;
        item.delay_s = delay;
        item.value = value;
        item.seq = seq;

        Queue_Enqueue(&qA, item);
    }

    pthread_mutex_lock(&file_mutex);
    producers_done++;
    int last = (producers_done == P_global);
    pthread_mutex_unlock(&file_mutex);

    if (last) {
        for (int i = 0; i < W_global; i++) {
            Item done;
            done.delay_s = -1;
            done.seq = -1;
            done.value = -1;
            Queue_Enqueue(&qA, done);
        }
    }
    return NULL;
}

void *worker(void *arg)
{
    Item item;
    while(1){
        if (Queue_Dequeue(&qA, &item) == -1){
            continue;
        } 
        if (item.seq == -1){
            break;
        }

        usleep(item.delay_s * 1000);
        item.value = item.value * 3;
        Queue_Enqueue(&qB, item);
    }

    pthread_mutex_lock(&out_mutex);
    workers_done++;
    int last = (workers_done == W_global);
    pthread_mutex_unlock(&out_mutex);

    if (last) {
        for (int i = 0; i < C_global; i++) {
            Item done;
            done.delay_s = -1;
            done.seq = -1;
            done.value = -1;
            Queue_Enqueue(&qB, done);
        }
    }
    return NULL;
}

void *consumer(void *arg)
{
    Item item;
    while(1){
        if(Queue_Dequeue(&qB, &item) == -1){
            continue;
        } 
        if (item.seq == -1){
            break;
        }

        pthread_mutex_lock(&out_mutex);
        if(item.seq >= out_cap){
            int new_cap = item.seq + 64;
            out_values = realloc(out_values, new_cap * sizeof(int));
            out_ready  = realloc(out_ready,  new_cap * sizeof(int));
            for (int i = out_cap; i < new_cap; i++) out_ready[i] = 0;
            out_cap = new_cap;
        }
        out_values[item.seq] = item.value;
        out_ready[item.seq]  = 1;
        while (out_next < out_cap && out_ready[out_next])
            printf("%d\n", out_values[out_next++]);
        pthread_mutex_unlock(&out_mutex);
    }
    return NULL;
}

/*                                                              
Usage: ./pipeline <input_file> [P] [W] [C]                      
                                                               
input_file - each line contains <delay_s> <value>     
P          - number of producer threads  (default 2)           
W          - number of worker threads    (default 2)           
C          - number of consumer threads  (default 2)       
*/

int main(int argc, char *argv[])
{
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <input_file> [P] [W] [C]\n", argv[0]);
        return 1;
    }

    const char *filename = argv[1];
    int P = argc >= 3 ? atoi(argv[2]) : 2;
    int W = argc >= 4 ? atoi(argv[3]) : 2;
    int C = argc >= 5 ? atoi(argv[4]) : 2;

    P_global = P;
    W_global = W;
    C_global = C;

    input_file  = fopen(filename, "r");
    if (!input_file) { perror(filename); return 1; }
    // DO NOT CHANGE MAIN ABOVE THIS LINE                     //


    // ANY VARIABLE DECLARATIONS/INITIALIZATIONS CAN GO HERE //
    // ==================================================== //

    // seq_counter = 0;
    // p_remaining = P;
    // w_remaining = W;
    // out_values  = NULL;
    // out_ready   = NULL;
    // out_cap     = 0;
    // out_next    = 0;

    // ==================================================== //

    // DO NOT CHANGE CODE BELOW THIS LINE

    Queue_Init(&qA);
    Queue_Init(&qB);

    pthread_t *tp = malloc(sizeof(pthread_t) * P);
    pthread_t *tw = malloc(sizeof(pthread_t) * W);
    pthread_t *tc = malloc(sizeof(pthread_t) * C);

    for (int i = 0; i < P; i++)
        pthread_create(&tp[i], NULL, producer, NULL);
    for (int i = 0; i < W; i++)
        pthread_create(&tw[i], NULL, worker, NULL);
    for (int i = 0; i < C; i++)
        pthread_create(&tc[i], NULL, consumer, NULL);

    for (int i = 0; i < P; i++)
        pthread_join(tp[i], NULL);
    for (int i = 0; i < W; i++)
        pthread_join(tw[i], NULL);
    for (int i = 0; i < C; i++)
        pthread_join(tc[i], NULL);

    // DEALLOCATE VARIABLES (IF NEEDED) BELOW THIS LINE
    // ==================================================== //

    // free(out_values);
    // free(out_ready);

    // ==================================================== //
    // DO NOT CHANGE LINES BELOW
    fclose(input_file);

    free(tp);
    free(tw);
    free(tc);

    Queue_Destroy(&qA);
    Queue_Destroy(&qB);

    return 0;
}