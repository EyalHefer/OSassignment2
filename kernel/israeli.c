#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "proc.h"

#define ISRAELI_MAXLOCKS 15
#define ISRAELI_MAXWAIT  16

struct israeli_lock {
  struct spinlock lk;
  int active;
  int held;
  int holder_gid;
  int favoritism;                   // 0–100 percent
  struct proc *queue[ISRAELI_MAXWAIT];
  int count;
};

static struct israeli_lock israeli_locks[ISRAELI_MAXLOCKS];

void
israeliinit(void)
{
  for (int i = 0; i < ISRAELI_MAXLOCKS; i++) {
    initlock(&israeli_locks[i].lk, "israeli");
    israeli_locks[i].active = 0;
    israeli_locks[i].held   = 0;
    israeli_locks[i].count  = 0;
  }
}

void
setgid(int gid)
{
  myproc()->gid = gid;
}

int
getgid(void)
{
  return myproc()->gid;
}

int
israeli_create(int favoritism)
{
  if (favoritism < 0 || favoritism > 100)
    return -1;

  for (int i = 0; i < ISRAELI_MAXLOCKS; i++) {
    acquire(&israeli_locks[i].lk);
    if (!israeli_locks[i].active) {
      israeli_locks[i].active      = 1;
      israeli_locks[i].held        = 0;
      israeli_locks[i].holder_gid  = 0;
      israeli_locks[i].favoritism  = favoritism;
      israeli_locks[i].count       = 0;
      release(&israeli_locks[i].lk);
      return i;
    }
    release(&israeli_locks[i].lk);
  }
  return -1;
}

int
israeli_acquire(int lock_id)
{
  if (lock_id < 0 || lock_id >= ISRAELI_MAXLOCKS)
    return -1;

  struct israeli_lock *il = &israeli_locks[lock_id];
  struct proc *p = myproc();

  acquire(&il->lk);

  if (!il->active) {
    release(&il->lk);
    return -1;
  }

  if (!il->held) {
    il->held       = 1;
    il->holder_gid = p->gid;
    release(&il->lk);
    return 0;
  }

  // Lock is held — enqueue and sleep until chosen as next holder.
  if (il->count >= ISRAELI_MAXWAIT) {
    release(&il->lk);
    return -1;
  }

  il->queue[il->count] = p;
  il->count++;

  // Sleep on our own struct proc* as the channel.
  // israeli_release will call wakeup(p) when it selects us.
  sleep(p, &il->lk);

  // When we wake up here, il->held == 1 and il->holder_gid == p->gid.
  release(&il->lk);
  return 0;
}

int
israeli_release(int lock_id)
{
  if (lock_id < 0 || lock_id >= ISRAELI_MAXLOCKS)
    return -1;

  struct israeli_lock *il = &israeli_locks[lock_id];

  acquire(&il->lk);

  if (!il->active || !il->held) {
    release(&il->lk);
    return -1;
  }

  if (il->count == 0) {
    // No waiters — simply release.
    il->held       = 0;
    il->holder_gid = 0;
    release(&il->lk);
    return 0;
  }

  // Select the next holder.
  int G = il->holder_gid;
  int c = il->favoritism;
  int chosen_pos = 0; // default: FIFO head

  // Find the earliest waiter that shares the current holder's gid.
  int same_gid_pos = -1;
  for (int i = 0; i < il->count; i++) {
    if (il->queue[i]->gid == G) {
      same_gid_pos = i;
      break;
    }
  }

  if (same_gid_pos >= 0) {
    // With probability c%, prefer the same-gid waiter.
    uint r = lcg_rand() % 100;
    if ((int)r < c)
      chosen_pos = same_gid_pos;
  }

  struct proc *chosen = il->queue[chosen_pos];

  // Remove chosen from queue by shifting later elements left.
  for (int i = chosen_pos; i < il->count - 1; i++)
    il->queue[i] = il->queue[i + 1];
  il->count--;

  // Transfer lock ownership to chosen (il->held stays 1).
  il->holder_gid = chosen->gid;

  wakeup(chosen);
  release(&il->lk);
  return 0;
}

int
israeli_destroy(int lock_id)
{
  if (lock_id < 0 || lock_id >= ISRAELI_MAXLOCKS)
    return -1;

  struct israeli_lock *il = &israeli_locks[lock_id];

  acquire(&il->lk);
  if (!il->active) {
    release(&il->lk);
    return -1;
  }
  il->active = 0;
  il->held   = 0;
  il->count  = 0;
  release(&il->lk);
  return 0;
}
