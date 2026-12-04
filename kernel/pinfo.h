struct pinfo {
  int pid;
  int ppid;
  int state;
  uint64 sz;
  char name[16];
  int queue;
  uint wait_ticks;
  int burst_time;
  int confidence;
};