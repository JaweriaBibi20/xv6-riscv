#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

#define BUF_SIZE 5
#define N_ITEMS  15

int
main(void)
{
  int p[2];
  if(pipe(p) < 0){
    printf("prodcons: pipe failed\n");
    exit(1);
  }

  int empty = sem_open(BUF_SIZE);
  int full  = sem_open(0);
  int mutex = sem_open(1);

  if(empty < 0 || full < 0 || mutex < 0){
    printf("prodcons: sem_open failed\n");
    exit(1);
  }

  int pid = fork();
  if(pid < 0){
    printf("prodcons: fork failed\n");
    exit(1);
  }

  if(pid == 0){
    close(p[0]);
    for(int i = 1; i <= N_ITEMS; i++){
      sem_wait(empty);
      sem_wait(mutex);

      if(write(p[1], &i, sizeof(i)) != sizeof(i)){
        printf("producer: write error\n");
        sem_post(mutex);
        exit(1);
      }
      printf("[Producer] Produced: %d\n", i);

      sem_post(mutex);
      sem_post(full);
    }
    close(p[1]);
    exit(0);
  } else {
    close(p[1]);
    for(int expected = 1; expected <= N_ITEMS; expected++){
      int val = 0;
      sem_wait(full);
      sem_wait(mutex);

      if(read(p[0], &val, sizeof(val)) != sizeof(val)){
        printf("consumer: read error\n");
        sem_post(mutex);
        exit(1);
      }
      printf("[Consumer] Consumed: %d\n", val);
      if(val != expected){
        printf("ERROR: expected %d but got %d\n", expected, val);
      }

      sem_post(mutex);
      sem_post(empty);
    }
    close(p[0]);
    wait(0);
    printf("prodcons: completed %d items successfully\n", N_ITEMS);
    exit(0);
  }
}