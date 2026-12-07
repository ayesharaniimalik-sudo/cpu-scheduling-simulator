#ifndef WORKLOAD_GENERATOR_H
#define WORKLOAD_GENERATOR_H

#include "Process.h"

// ---------------------------------------------------------------------------
// WorkloadGenerator - makes random processes.
// Uses its own random number generator (a linear congruential generator)
// so the same seed gives exactly the same processes on every computer
// (rand() gives different numbers on Windows and Linux).
//
// Rules for each new process:
//   arrival gap from the previous process: 0..44 time units
//   burst: 70% short (1..10), 30% long (20..100)
//   priority: 0..9
// Shared by the main program and the stand-alone generator in data/.
// ---------------------------------------------------------------------------
class WorkloadGenerator {
private:
    unsigned long long state;
    long long lastArrival;

public:
    explicit WorkloadGenerator(unsigned long long seed) : state(seed), lastArrival(0) {}

    // Random number in [0, limit). Knuth's MMIX LCG constants.
    long long nextInt(long long limit) {
        state = state * 6364136223846793005ULL + 1442695040888963407ULL;
        return (long long)((state >> 33) % (unsigned long long)limit);
    }

    // Creates the next process. The first process (pid 1) arrives at time 0.
    Process next(int pid) {
        long long arrival = (pid == 1) ? 0 : lastArrival + nextInt(45);
        lastArrival = arrival;
        long long burst;
        if (nextInt(100) < 70) burst = 1 + nextInt(10);    // short job
        else burst = 20 + nextInt(81);                     // long job
        int priority = (int)nextInt(10);
        return Process(pid, arrival, burst, priority);
    }
};

#endif
