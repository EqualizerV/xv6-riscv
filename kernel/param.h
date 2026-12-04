#define NPROC       64                // maximum number of processes
#define NCPU        8                 // maximum number of CPUs
#define NOFILE      16                // open files per process
#define NFILE       100               // open files per system
#define NINODE      50                // maximum number of active i-nodes
#define NDEV        10                // maximum major device number
#define ROOTDEV     1                 // device number of file system root disk
#define MAXARG      32                // max exec arguments
#define MAXOPBLOCKS 10                // max # of blocks any FS op writes
#define LOGBLOCKS   (MAXOPBLOCKS * 3) // max data blocks in on-disk log
#define NBUF        (MAXOPBLOCKS * 3) // size of disk block cache
#define FSSIZE      2000              // size of file system in blocks
#define MAXPATH     128               // maximum file path name
#define USERSTACK   1                 // user stack pages
#define RR_QUANTUM         5   // Round Robin time quantum (ticks)
#define AGING_TICKS        800 // Ticks waiting before priority boost
#define QUEUE_RR           1   // Level 1: Round Robin
#define QUEUE_SJF          2   // Level 2: Approximate SJF
#define QUEUE_FCFS         3   // Level 3: FCFS
#define DEFAULT_BURST_TIME 2   // Default SJF burst time
#define DEFAULT_CONFIDENCE 50  // Default SJF confidence (0..100)