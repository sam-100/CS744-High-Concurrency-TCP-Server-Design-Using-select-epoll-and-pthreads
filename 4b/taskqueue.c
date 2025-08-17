#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>

// Global variables
long sum = 0;
long odd = 0;
long even = 0;
long min = INT_MAX;
long max = INT_MIN;
bool done = false;
typedef struct task {
    char type;
    long time;
} task;
task *task_queue;

int queue_index = 0, queue_size;
pthread_mutex_t queue_index_lock, console, global_vars;


void processtask(long number);

void processtask(long number)
{
    // simulate burst time
    sleep(number);

    // update global variables
    pthread_mutex_lock(&global_vars);
    sum += number;
    if (number % 2 == 1)
    {
        odd++;
    }
    else
    {
        even++;
    }
    if (number < min)
    {
        min = number;
    }
    if (number > max)
    {
        max = number;
    }
    pthread_mutex_unlock(&global_vars);
}


void console_write(const char *msg) {
    pthread_mutex_lock(&console);
    printf("%s\n", msg);
    pthread_mutex_unlock(&console);
}

void *worker_thread() {
    while(1) {
        // get the next task index and increment it 
        int curr;
        pthread_mutex_lock(&queue_index_lock);
        if(queue_index >= queue_size)
        {
            pthread_mutex_unlock(&queue_index_lock);
            break;
        }
        curr = queue_index;
        queue_index++;
        pthread_mutex_unlock(&queue_index_lock);
        
        // process the task
        if(task_queue[curr].type == 'p')
        {
            processtask(task_queue[curr].time);
            console_write("Task Completed");
        }
        else
        {
            sleep(task_queue[curr].time);
            console_write("Wait Over");
        }
    }
}


int main(int argc, char *argv[])
{
    if (argc != 3)
    {
        printf("Usage: <infile> <worker_threads_count>\n");
        exit(EXIT_FAILURE);
    }
    char *fn = argv[1];
    int w_cnt = atoi(argv[2]);
    pthread_t *thread_pool = malloc(w_cnt*sizeof(pthread_t));
    
    // Read from file
    FILE *fin = fopen(fn, "r");
    long t;
    fscanf(fin, "%ld\n", &t);
    printf("The number of tasks are : %ld \n", t);
    char type;
    long num;

    task_queue = malloc(t*sizeof(task));
    queue_size = t;

    int i = 0;
    while (fscanf(fin, "%c %ld\n", &type, &num) == 2)
    {
        if (type == 'p' || type == 'w')
        {
            task_queue[i++] = (task){type, num};
        }
        else
        {
            printf("ERROR: Type Unrecognizable: '%c'\n", type);
            exit(EXIT_FAILURE);
        }
    }

    // todo: launch all the threads
    for(int i=0; i<w_cnt; i++)
        pthread_create(thread_pool+i, NULL, worker_thread, NULL);

    // todo: wait for all the tasks to finish
    for(int i=0; i<w_cnt; i++)
        pthread_join(thread_pool[i], NULL);

    fclose(fin);
    // Print global variables
    printf("%ld %ld %ld %ld %ld\n", sum, odd, even, min, max);

    return (EXIT_SUCCESS);
}