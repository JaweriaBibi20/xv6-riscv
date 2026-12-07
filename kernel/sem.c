#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "param.h"
#include "spinlock.h"
#include "proc.h"

#define NSEMS 32

struct sem {
  int value;
  int active;
  struct spinlock lock;
};

static struct sem sems[NSEMS];
static struct spinlock semtable_lock;

void
seminit(void)
{
  initlock(&semtable_lock, "semtable");
  for(int i = 0; i < NSEMS; i++){
    initlock(&sems[i].lock, "sem");
    sems[i].value = 0;
    sems[i].active = 0;
  }
}

int
sem_open(int init_val)
{
  if(init_val < 0)
    return -1;

  acquire(&semtable_lock);
  for(int i = 0; i < NSEMS; i++){
    acquire(&sems[i].lock);
    if(!sems[i].active){
      sems[i].value = init_val;
      sems[i].active = 1;
      release(&sems[i].lock);
      release(&semtable_lock);
      return i;
    }
    release(&sems[i].lock);
  }
  release(&semtable_lock);
  return -1;
}

int
sem_wait(int sem_id)
{
  if(sem_id < 0 || sem_id >= NSEMS)
    return -1;

  struct sem *s = &sems[sem_id];
  acquire(&s->lock);
  if(!s->active){
    release(&s->lock);
    return -1;
  }

  while(s->value <= 0){
    if(killed(myproc())){
      release(&s->lock);
      return -1;
    }
    sleep_prepare(s);
    release(&s->lock);
    sleep();
    acquire(&s->lock);
  }

  s->value--;
  release(&s->lock);
  return 0;
}

int
sem_post(int sem_id)
{
  if(sem_id < 0 || sem_id >= NSEMS)
    return -1;

  struct sem *s = &sems[sem_id];
  acquire(&s->lock);
  if(!s->active){
    release(&s->lock);
    return -1;
  }

  s->value++;
  wakeup(s);
  release(&s->lock);
  return 0;
}