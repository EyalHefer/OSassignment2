#ifndef ISRAELI_LOCK_H
#define ISRAELI_LOCK_H
#include "spinlock.h"

#define MAX_WAITING  16   
#define MAX_LOCKS    16     // Maximum number of locks in the system.  
#define MAX_TEAMS 3

extern int team_scores[MAX_TEAMS];

struct israeli_lock {
  int active;                 // Is this lock existing?       
  int locked;                 // Is the lock held?
  int favoritism;             // 0–100 percent chance of favoring the current holder.
  int holder_gid;             // GID of the current holder (if any).
  int queue[MAX_WAITING];     // Queue of waiting GIDs.
  int queue_size;             // Number of waiting GIDs in the queue.
  struct spinlock lk;         // Spinlock to protect this struct.
};

void   scores_init(void);
int    get_score(int GID);
int    increment_score(int GID);

#endif