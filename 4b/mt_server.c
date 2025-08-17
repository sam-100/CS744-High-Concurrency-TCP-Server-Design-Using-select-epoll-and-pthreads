#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/ip.h>
#include <strings.h>
#include <time.h>
#include <pthread.h>


void error(const char *msg) {
	printf("%s\n", msg);
	exit(1);
}

typedef struct Queue
{
	int *arr;
	int front, rear;
	int capacity;
	pthread_mutex_t mutex_lck;
	int size;
	pthread_cond_t not_empty;
} Queue;

void q_init(Queue *queue, int cap) {
	queue->capacity = cap;
	queue->arr = malloc(sizeof(int)*cap);
	queue->front = queue->rear = -1;
	pthread_mutex_init(&queue->mutex_lck, NULL);
	queue->size=0;
	pthread_cond_init(&queue->not_empty, NULL);
}

void q_grow(Queue *queue) {
	printf("Mallocing for capacity = %d\n", queue->capacity);
	int *new_arr = malloc(2*queue->capacity*sizeof(int));
	for(int i=0; i<queue->capacity; i++)
		new_arr[i] = queue->arr[(queue->front+i)%queue->capacity];
	free(queue->arr);
	queue->arr = new_arr;
	queue->front = 0;
	queue->rear = queue->capacity-1;
	queue->capacity *= 2;
}

int q_empty(Queue *queue) {
	return (queue->front == -1) && (queue->rear == -1);
}

int q_full(Queue *queue) {
    return ((queue->rear + 1) % queue->capacity == queue->front);
}

void enque(Queue *queue, int val) {
	if(q_empty(queue))
	{
		queue->front = queue->rear = 0;
		queue->arr[0] = val;
		return;
	}
	if (q_full(queue))
		q_grow(queue);
	queue->rear = (queue->rear+1)%queue->capacity;
	queue->arr[queue->rear] = val;
	return;
}

int deque(Queue *queue) {
	if(q_empty(queue))
		return 0;
	int val = queue->arr[queue->front];
	queue->front = (queue->front+1)%queue->capacity;
	if(queue->front == (queue->rear+1)%queue->capacity)
		queue->front = queue->rear =  -1;
	return val;
}


int q_pop(Queue *queue) {
	pthread_mutex_lock(&queue->mutex_lck);
	while(q_empty(queue))
		pthread_cond_wait(&queue->not_empty, &queue->mutex_lck);
	int val = deque(queue);
	pthread_mutex_unlock(&queue->mutex_lck);
	return val;
}

void q_push(Queue *queue, int val) {
	pthread_mutex_lock(&queue->mutex_lck);
	enque(queue, val);
	pthread_mutex_unlock(&queue->mutex_lck);
	pthread_cond_signal(&queue->not_empty);	
}

void read_and_write(int fd) {
    char buffer[256];
    int n = read(fd, buffer, 256);
    buffer[n] = '\0';
    char *msg = "World";
    write(fd, msg, 5);
}

void *process_request(void *args) {
	Queue *queue = (Queue*)args;

	while(1) 
	{
		int fd = q_pop(queue);
		read_and_write(fd);
		close(fd);
	}
}

int main(int argc, char **argv) {

	if(argc < 3)
		error("Usage: <port_no> <thread_pool_size>");

	int portno = atoi(argv[1]);
	int thread_pool_size = atoi(argv[2]);

	int sockfd = socket(AF_INET, SOCK_STREAM, 0);
	if(sockfd < 0) 
		error("Usage: < ... >");

	struct sockaddr_in serv_addr;
	socklen_t serv_len = sizeof(serv_addr);
	bzero(&serv_addr, serv_len);
	serv_addr.sin_family = AF_INET;
	serv_addr.sin_port = htons(portno);
	serv_addr.sin_addr.s_addr = INADDR_ANY;
	
	if(bind(sockfd, (struct sockaddr *)&serv_addr, serv_len) < 0)
		error("Failed to bind!");
	
	if(listen(sockfd, 100) < 0)
		error("Failed to listen");
	
	Queue queue;
	q_init(&queue, 10);
	pthread_t thread_pool[thread_pool_size];

	for(int i=0; i<thread_pool_size; i++)
		pthread_create(thread_pool+i, NULL, process_request, (void*)&queue);

	printf("Thread pool created! Ready to accept connections ... \n");
	while(1)
	{
		struct sockaddr_in cli_addr;
		socklen_t cli_len = sizeof(cli_addr);
		bzero(&cli_addr, cli_len);
		int newfd = accept(sockfd, (struct sockaddr *)&cli_addr, &cli_len);
		q_push(&queue, newfd);
	}

	close(sockfd);
	return 0;
}

