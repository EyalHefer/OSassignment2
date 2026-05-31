#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "param.h"
#include "spinlock.h"
#include "proc.h"
#include "israeli_lock.h"

extern struct proc proc[];

struct israeli_lock locks[MAX_LOCKS];


void
israeli_lock_init(void)
{
  for (int i = 0; i < MAX_LOCKS; i++) {
    locks[i].active     = 0;
    locks[i].locked     = 0;
    locks[i].favoritism = 0;
    locks[i].holder_gid = 0;
    locks[i].queue_size = 0;
    initlock(&locks[i].lk, "israeli_lock");// Initialize the spinlock for each Israeli lock
  }
}

//input - fav presentage (0-100), output - lock id or -1 on failure
int
israeli_create(int favoritism)
{
  if (favoritism < 0 || favoritism > 100)
    return -1;
  //looking for an inactive lock to activate
  for (int i = 0; i < MAX_LOCKS; i++) {
    acquire(&locks[i].lk);
    if (!locks[i].active) {
      locks[i].active     = 1;
      locks[i].locked     = 0;
      locks[i].favoritism = favoritism;
      locks[i].holder_gid = 0;
      locks[i].queue_size = 0;
      release(&locks[i].lk);
      return i;
    }
    release(&locks[i].lk);
  }
  return -1;
}

//sign a process to the lock's queue, if the lock is already held. otherwise, acquire the lock for the process.
int
israeli_acquire(int lock_id)
{
  if (lock_id < 0 || lock_id >= MAX_LOCKS)
    return -1;

  struct israeli_lock *lk = &locks[lock_id];
  struct proc *p = myproc();

  acquire(&lk->lk);

  if (!lk->active) {
    release(&lk->lk);
    return -1;
  }

  if (!lk->locked) {
    lk->locked     = 1;
    lk->holder_gid = p->gid;
    __sync_synchronize();
    release(&lk->lk);
    return 0;
  }

  if (lk->queue_size >= MAX_WAITING) {
    release(&lk->lk);
    return -1;
  }
  lk->queue[lk->queue_size++] = p->pid;

  while (lk->locked || lk->queue[0] != p->pid) {
    sleep(lk, &lk->lk);
  }

  for (int i = 0; i < lk->queue_size - 1; i++)
    lk->queue[i] = lk->queue[i + 1];
  lk->queue_size--;

  lk->locked     = 1;
  lk->holder_gid = p->gid;
  __sync_synchronize();
  release(&lk->lk);
  return 0;
}

// release the lock and wake up one of the waiting processes (if any), giving preference to those in the same group as the current holder, according to the favoritism parameter.
int
israeli_release(int lock_id)
{
  if (lock_id < 0 || lock_id >= MAX_LOCKS)
    return -1;

  struct israeli_lock *lk = &locks[lock_id];

  acquire(&lk->lk);

  if (!lk->active || !lk->locked) {
    release(&lk->lk);
    return -1;
  }

  if (lk->queue_size == 0) {
    lk->locked     = 0;
    lk->holder_gid = 0;
    __sync_synchronize();
    release(&lk->lk);
    return 0;
  }

  int current_gid = lk->holder_gid;
  int chosen = 0;
  int same_group_idx = -1;

  for (int i = 0; i < lk->queue_size; i++) {
    struct proc *pp;
    for (pp = proc; pp < &proc[NPROC]; pp++) {
      if (pp->pid == lk->queue[i] && pp->gid == current_gid) {
        same_group_idx = i;
        break;
      }
    }
    if (same_group_idx != -1)
      break;
  }

  if (same_group_idx != -1) {
    uint r = lcg_rand() % 100;
    if (r < (uint)lk->favoritism)
      chosen = same_group_idx;
    else
      chosen = 0;
  }

  if (chosen != 0) {
    int tmp = lk->queue[chosen];
    for (int i = chosen; i > 0; i--)
      lk->queue[i] = lk->queue[i - 1];
    lk->queue[0] = tmp;
  }

  lk->locked     = 0;
  lk->holder_gid = 0;
  __sync_synchronize();

  wakeup(lk);
  release(&lk->lk);
  return 0;
}



int
israeli_destroy(int lock_id)
{
  if (lock_id < 0 || lock_id >= MAX_LOCKS)
    return -1;

  struct israeli_lock *lk = &locks[lock_id];

  acquire(&lk->lk);
  if (!lk->active) {
    release(&lk->lk);
    return -1;
  }
  lk->active     = 0;
  lk->locked     = 0;
  lk->queue_size = 0;
  release(&lk->lk);
  return 0;
}

// getter & setter for GID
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

int team_scores[MAX_TEAMS];
static struct spinlock scores_lock;

void
scores_init(void)
{
  initlock(&scores_lock, "scores");
  for (int i = 0; i < MAX_TEAMS; i++)
    team_scores[i] = 0;
}

int
get_score(int GID)
{
  if (GID < 0 || GID >= MAX_TEAMS)
    return -1;
  acquire(&scores_lock);
  int s = team_scores[GID];
  release(&scores_lock);
  return s;
}

int
increment_score(int GID)
{
  if (GID < 0 || GID >= MAX_TEAMS)
    return -1;
  acquire(&scores_lock);
  team_scores[GID]++;
  int s = team_scores[GID];
  release(&scores_lock);
  return s;
}

void
reset_scores(void)
{
  acquire(&scores_lock);
  for (int i = 0; i < MAX_TEAMS; i++)
    team_scores[i] = 0;
  release(&scores_lock);
}