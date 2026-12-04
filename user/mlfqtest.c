#include "kernel/types.h"
#include "kernel/param.h"
#include "user/user.h"

static char *
state_str(int state)
{
  static char *names[] = {"UNUSED",   "USED",    "SLEEPING",
                          "RUNNABLE", "RUNNING", "ZOMBIE"};
  if (state < 0 || state >= 6)
    return "UNKNOWN";
  return names[state];
}

static void
print_procs(const char *tag)
{
  struct pinfo entries[NPROC];
  int n = getprocs(entries, NPROC);

  printf("\n=== %s ===\n", tag);
  printf("PID\tPPID\tSTATE\t\tQUEUE\tWAIT\tBURST\tCONF\tNAME\n");
  for (int i = 0; i < n; i++) {
    printf("%d\t%d\t%s\t%d\t%u\t%d\t%d\t%s\n", entries[i].pid, entries[i].ppid,
           state_str(entries[i].state), entries[i].queue, entries[i].wait_ticks,
           entries[i].burst_time, entries[i].confidence, entries[i].name);
  }
}

static int
my_queue(void)
{
  struct pinfo entries[NPROC];
  int pid = getpid();
  int n = getprocs(entries, NPROC);

  for (int i = 0; i < n; i++) {
    if (entries[i].pid == pid)
      return entries[i].queue;
  }
  return -1;
}

static void
burn_step(void)
{
  volatile int x = 0;
  for (int i = 0; i < 10000; i++)
    x += i;
}

int
main(void)
{
  int p1[2], p2[2], p3[2];
  int c1, c2, c3;

  if (pipe(p1) < 0 || pipe(p2) < 0 || pipe(p3) < 0) {
    fprintf(2, "mlfqtest: pipe failed\n");
    exit(1);
  }

  c1 = fork();
  if (c1 == 0) {
    int t0;
    close(p1[1]);
    close(p2[0]);
    close(p2[1]);
    close(p3[0]);
    close(p3[1]);

    if (read(p1[0], &t0, sizeof(t0)) != sizeof(t0))
      exit(1);
    close(p1[0]);

    // Hold Queue 3 (FCFS) so c2 and c3 starve and age to Queue 2
    while (uptime() - t0 < 1050)
      burn_step();

    exit(0);
  }

  c2 = fork();
  if (c2 == 0) {
    int t0;
    uint64 work = 0;
    close(p2[1]);
    close(p1[0]);
    close(p1[1]);
    close(p3[0]);
    close(p3[1]);

    if (read(p2[0], &t0, sizeof(t0)) != sizeof(t0))
      exit(1);
    close(p2[0]);

    print_procs("After Q3 -> Q2 aging (800 ticks)");

    // Phase 3: SJF competition in Queue 2 (burst=5, conf=80)
    while (uptime() - t0 < 950) {
      burn_step();
      work++;
    }
    printf("[SJF] c2 (pid=%d, burst=5, conf=80) work = %lu\n", getpid(), work);

    // Phase 4: monopolize Queue 2 so c3 ages from Q2 -> Q1
    setburst(getpid(), 1, 100);
    while (uptime() - t0 < 1850)
      burn_step();

    exit(0);
  }

  c3 = fork();
  if (c3 == 0) {
    int t0;
    uint64 work = 0;
    int last_tick = -1;
    close(p3[1]);
    close(p1[0]);
    close(p1[1]);
    close(p2[0]);
    close(p2[1]);

    if (read(p3[0], &t0, sizeof(t0)) != sizeof(t0))
      exit(1);
    close(p3[0]);

    // Phase 3: SJF competition in Queue 2 (burst=20, conf=90)
    while (uptime() - t0 < 950) {
      burn_step();
      work++;
    }
    printf("[SJF] c3 (pid=%d, burst=20, conf=90) work = %lu\n", getpid(), work);

    // Phase 4: wait in Queue 2 until aged to Queue 1
    while (uptime() - t0 < 1850) {
      burn_step();
      int now = uptime();
      if (now != last_tick) {
        last_tick = now;
        if (my_queue() == QUEUE_RR) {
          print_procs("After Q2 -> Q1 aging (800 ticks)");
          break;
        }
      }
    }

    exit(0);
  }

  close(p1[0]);
  close(p2[0]);
  close(p3[0]);

  setburst(c2, 5, 80);
  setburst(c3, 20, 90);

  print_procs("Initial state (init/sh in Q1, new procs in Q3)");

  printf("\nStarting test (800 ticks per aging step ~= 80 seconds)...\n");
  printf(
    "c1=%d (FCFS hog), c2=%d (burst=5, conf=80), c3=%d (burst=20, conf=90)\n",
    c1, c2, c3);

  int t0 = uptime();
  write(p1[1], &t0, sizeof(t0));
  write(p2[1], &t0, sizeof(t0));
  write(p3[1], &t0, sizeof(t0));

  close(p1[1]);
  close(p2[1]);
  close(p3[1]);

  wait(0);
  wait(0);
  wait(0);

  printf("\nmlfqtest: DONE\n");
  exit(0);
}