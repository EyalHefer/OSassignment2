#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

#define NTEAMS    3
#define NRUNNERS  5
#define TARGET    30

void
run_race(int favoritism)
{
    printf("\n=== Race (favoritism=%d) ===\n", favoritism);
    int lock_id = israeli_create(favoritism);
    // Reset team scores each time we run 
    reset_scores();

    //create NRUNNERS processes for each team when there is NTEAMS in total.
    for (int t = 0; t < NTEAMS; t++) {
        for (int r = 0; r < NRUNNERS; r++) {
            int pid = fork();
            if (pid == 0) {
            //each runner sets its GID number
            setgid(t);
            //for each process try to aquire the lock again and again
            while (1) {
                //try to acquire the lock
                israeli_acquire(lock_id);
                int done = 0;
                //check if any team has reached the target score
                for (int i = 0; i < NTEAMS; i++) {
                    if (get_score(i) >= TARGET) {
                    // If a team has won, release the lock and exit
                    done = 1;
                    break;
                    }
                }
                //if one of the team won, realse lock and exit
                if (done) {
                    israeli_release(lock_id);
                    exit(0);
                } 
                //otherwise, increment score of the team, 
                //print the message, 
                //release the lock and sleep for a while before trying again.
                int score = increment_score(t);
                printf("Runner %d (Team %d) acquired the baton\nTeam %d score = %d\n",getpid(), t, t, score);
                israeli_release(lock_id);
                sleep(1);
                }
            }
        }
    }
    //the parent process waits for all runner processes to finish
    for (int i = 0; i < NTEAMS * NRUNNERS; i++)
        wait(0);


    printf("\n--- Results (favoritism=%d) ---\n", favoritism);
    int winner = -1;
    int max_score = -1;
    //looking for the team with the target score
    for (int t = 0; t < NTEAMS; t++) {
        int s = get_score(t);
        printf("Team %d: %d points\n", t, s);
        if (s > max_score) {
        max_score = s;
        winner = t;
        }
    }
    printf("Winner: Team %d with %d points\n", winner, max_score);
    israeli_destroy(lock_id);
}

int
main(void)
{
  run_race(0);    
  run_race(50);   
  run_race(100);  

  exit(0);
}