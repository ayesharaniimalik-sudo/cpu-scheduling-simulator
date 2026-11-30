#ifndef PROCESS_H
#define PROCESS_H

// ---------------------------------------------------------------------------
// Process
// One row of the process table (a simple Process Control Block).
// The first four fields are the input and are saved to the file.
// The other fields are filled in while a scheduling algorithm runs and are
// reset before every run, so the same processes can be reused by every
// algorithm.
// ---------------------------------------------------------------------------
struct Process {
    // ----- input fields -----
    int pid;               // unique process ID (key of the hash table)
    long long arrival;     // time the process arrives
    long long burst;       // CPU time it needs
    int priority;          // 0 = most important

    // ----- runtime fields -----
    long long remaining;   // CPU time still needed
    long long startTime;   // first time it got the CPU (-1 = not yet)
    long long finishTime;  // time it finished (-1 = not yet)
    int level;             // current MLFQ level (0 = top level)

    Process() : pid(0), arrival(0), burst(0), priority(0) { resetRuntime(); }

    Process(int id, long long arrivalTime, long long burstTime, int prio)
        : pid(id), arrival(arrivalTime), burst(burstTime), priority(prio) {
        resetRuntime();
    }

    // Prepare the process for a new simulation run.
    void resetRuntime() {
        remaining = burst;
        startTime = -1;
        finishTime = -1;
        level = 0;
    }

    long long turnaround() const { return finishTime - arrival; }   // TAT = finish - arrival
    long long waiting() const { return turnaround() - burst; }      // WT  = TAT - burst
    long long response() const { return startTime - arrival; }     // RT  = first run - arrival
};

#endif
