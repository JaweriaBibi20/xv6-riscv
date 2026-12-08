#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "riscv.h"
#include "spinlock.h"
#include "proc.h"
#include "defs.h"

#define KLOG_SIZE 4096

struct {
  struct spinlock lock;
  char buf[KLOG_SIZE];
  uint r;      // read index (oldest byte)
  uint w;      // write index (next free slot)
  uint count;  // current number of stored bytes (0 .. KLOG_SIZE)
} klog;

void
kloginit(void)
{
  initlock(&klog.lock, "klog");
  klog.r = 0;
  klog.w = 0;
  klog.count = 0;
}

void
klogputc(int c)
{
  acquire(&klog.lock);

  klog.buf[klog.w] = (char)c;
  klog.w = (klog.w + 1) % KLOG_SIZE;

  if (klog.count < KLOG_SIZE) {
    klog.count++;
  } else {
    // Buffer full: oldest byte overwritten, so advance read pointer
    klog.r = (klog.r + 1) % KLOG_SIZE;
  }

  release(&klog.lock);
}

// Copies up to `max` oldest-to-newest bytes into `dst`.
// Returns number of bytes copied (0 if empty).
int
klogread(char *dst, int max)
{
  int n = 0;

  if (max <= 0)
    return 0;

  acquire(&klog.lock);

  uint avail = klog.count;
  int to_copy = ((uint)max < avail) ? max : (int)avail;
  uint idx = klog.r;

  for (int i = 0; i < to_copy; i++) {
    dst[i] = klog.buf[idx];
    idx = (idx + 1) % KLOG_SIZE;
    n++;
  }

  release(&klog.lock);
  return n;
}