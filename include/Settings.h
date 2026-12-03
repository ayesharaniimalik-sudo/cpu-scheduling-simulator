#ifndef SETTINGS_H
#define SETTINGS_H

// ---------------------------------------------------------------------------
// Settings - all numbers that change how the algorithms behave.
// Saved to data/settings.txt so they are kept after the program closes.
// ---------------------------------------------------------------------------
struct Settings {
    int rrQuantum;        // Round Robin time quantum
    int agingInterval;    // wait this many time units -> priority improves by 1 (0 = aging off)
    int mlfqLevels;       // number of MLFQ levels (at least 3)
    int mlfqBaseQuantum;  // quantum of level 0; each lower level doubles it; last level is FCFS
    int boostPeriod;      // every boostPeriod time units all MLFQ processes go back to level 0 (0 = off)
    int ganttBlocks;      // how many Gantt blocks to print in the console

    Settings()
        : rrQuantum(4), agingInterval(10), mlfqLevels(3), mlfqBaseQuantum(4),
          boostPeriod(100), ganttBlocks(30) {}
};

#endif
