#include <stdlib.h>
#include <stdio.h>
#include <pthread.h>
#include "common.h"

int account_balance = 0;
pthread_mutex_t lock;

void *increment(void *amt)
{
    int amount = *(int *)amt;
    for (int i = 0; i < 1000000; i++)
    {
        pthread_mutex_lock(&lock);
        for(int j=0; j<amount; j++)
            account_balance++;
        pthread_mutex_unlock(&lock);
    }
}

int main(int argc, char *argv[])
{
    double start = GetTime();
    int threadNum = atoi(argv[1]);
    pthread_t th[threadNum];
    int i, amt = 2048/threadNum;
    for (i = 0; i < threadNum; i++)
    {
        if (pthread_create(th + i, NULL, &increment, &amt) != 0)
        {
            perror("Failed to create thread");
            return 1;
        }
        printf("Transaction %d has started\n", i);
    }
    for (i = 0; i < threadNum; i++)
    {
        if (pthread_join(th[i], NULL) != 0)
        {
            return 2;
        }
        printf("Transaction %d has finished\n", i);
    }
    printf("Account Balance is : %d\n", account_balance);
    double end = GetTime();
    printf("Time spent: %d ms", (int)((end-start)*1000));
    return 0;
}


