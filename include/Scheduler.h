#ifndef SCHEDULER_H
#define SCHEDULER_H

#include <string>
#include "ProcessTable.h"
#include "GanttChart.h"
#include "Settings.h"

// Result of one algorithm run.
struct SimResult {
    std::string name;
    int processCount;
    double avgWaiting;
    double avgTurnaround;
    double avgResponse;
    long long maxWaiting;
    int contextSwitches;
    double cpuUtilization;   // percent
    long long makespan;      // time when the last process finished
    double runTimeMs;        // how long the simulation took on this computer
    bool allFinished;
};

// Item stored in the min-heap. Smaller key first, then earlier arrival, then smaller PID.
struct HeapItem {
    long long key;
    long long arrival;
    int pid;
    HeapItem() : key(0), arrival(0), pid(0) {}
    HeapItem(long long k, long long a, int id) : key(k), arrival(a), pid(id) {}
    bool operator<(const HeapItem& other) const {
        if (key != other.key) return key < other.key;
        if (arrival != other.arrival) return arrival < other.arrival;
        return pid < other.pid;
    }
};

// ---------------------------------------------------------------------------
// Scheduler - the scheduling algorithms.
// Every algorithm:
//   1. resets all processes,
//   2. walks the process list (sorted by arrival) to add arrivals to its
//      ready structure,
//   3. picks a process, runs it for a slice, records the slice in the Gantt chart,
//   4. stops when every process has finished.
// Ready structures hold only PIDs; the hash table turns a PID into the process.
// ---------------------------------------------------------------------------
class Scheduler {
private:
    static void runSlice(Process* p, long long& time, long long length, GanttChart& gantt);

public:
    static const int ALGORITHM_COUNT = 6;

    static void runFCFS(ProcessTable& table, GanttChart& gantt);
    static void runRoundRobin(ProcessTable& table, GanttChart& gantt, int quantum);
    static void runSJF(ProcessTable& table, GanttChart& gantt);
    static void runPriority(ProcessTable& table, GanttChart& gantt, int agingInterval);
    static void runMLFQ(ProcessTable& table, GanttChart& gantt,
                        int levels, int baseQuantum, int boostPeriod);

    // Averages and other numbers after a run.
    static SimResult computeMetrics(const std::string& name, const ProcessTable& table,
                                    const GanttChart& gantt);

    // Runs algorithm number 0..5 (see algorithmName) with the given settings and measures it.
    //   0 FCFS, 1 Round Robin, 2 SJF, 3 Priority (no aging), 4 Priority + aging, 5 MLFQ
    static SimResult runAlgorithm(int which, ProcessTable& table, GanttChart& gantt,
                                  const Settings& settings);
    static std::string algorithmName(int which, const Settings& settings);
};

#endif
