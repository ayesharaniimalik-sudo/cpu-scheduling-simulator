#include "Scheduler.h"
#include "Queue.h"
#include "CircularQueue.h"
#include "MinHeap.h"
#include <ctime>

// Runs process p for 'length' time units starting at 'time' and records it.
void Scheduler::runSlice(Process* p, long long& time, long long length, GanttChart& gantt) {
    if (p->startTime < 0) p->startTime = time;   // first time on the CPU
    gantt.add(p->pid, time, time + length);
    time += length;
    p->remaining -= length;
    if (p->remaining == 0) p->finishTime = time;
}

// ===========================================================================
// FCFS - First Come, First Served (non-preemptive)
// Ready structure: Queue. The process that arrived first runs to completion.
// ===========================================================================
void Scheduler::runFCFS(ProcessTable& table, GanttChart& gantt) {
    table.resetRuntime();
    gantt.clear();
    Queue<int> ready;
    ListNode<Process>* next = table.first();   // next process that has not arrived yet
    long long time = 0;
    int finished = 0;
    int total = table.size();

    while (finished < total) {
        // 1. Add every process that has arrived by now.
        while (next != nullptr && next->data.arrival <= time) {
            ready.enqueue(next->data.pid);
            next = next->next;
        }
        // 2. Nothing ready: the CPU is idle until the next arrival.
        if (ready.isEmpty()) {
            if (next == nullptr) break;   // safety, should not happen
            gantt.add(IDLE_PID, time, next->data.arrival);
            time = next->data.arrival;
            continue;
        }
        // 3. Run the first process in the queue until it finishes.
        int pid;
        ready.dequeue(pid);
        Process* p = table.find(pid);
        runSlice(p, time, p->remaining, gantt);
        finished++;
    }
}

// ===========================================================================
// Round Robin (preemptive, time quantum)
// Ready structure: CircularQueue. Each process runs for at most 'quantum'
// time units, then goes to the back of the queue. Processes that arrived
// during the slice are added BEFORE the preempted process (textbook rule).
// ===========================================================================
void Scheduler::runRoundRobin(ProcessTable& table, GanttChart& gantt, int quantum) {
    table.resetRuntime();
    gantt.clear();
    if (quantum < 1) quantum = 1;
    CircularQueue<int> ready;
    ListNode<Process>* next = table.first();
    long long time = 0;
    int finished = 0;
    int total = table.size();

    while (finished < total) {
        while (next != nullptr && next->data.arrival <= time) {
            ready.enqueue(next->data.pid);
            next = next->next;
        }
        if (ready.isEmpty()) {
            if (next == nullptr) break;
            gantt.add(IDLE_PID, time, next->data.arrival);
            time = next->data.arrival;
            continue;
        }
        int pid;
        ready.dequeue(pid);
        Process* p = table.find(pid);
        long long slice = (p->remaining < quantum) ? p->remaining : quantum;
        runSlice(p, time, slice, gantt);

        // Arrivals during the slice join the queue first.
        while (next != nullptr && next->data.arrival <= time) {
            ready.enqueue(next->data.pid);
            next = next->next;
        }
        if (p->remaining == 0) finished++;
        else ready.enqueue(pid);            // not finished: back of the queue
    }
}

// ===========================================================================
// SJF - Shortest Job First (non-preemptive)
// Ready structure: MinHeap with key = burst time. When the CPU is free the
// shortest waiting job runs to completion.
// ===========================================================================
void Scheduler::runSJF(ProcessTable& table, GanttChart& gantt) {
    table.resetRuntime();
    gantt.clear();
    MinHeap<HeapItem> ready;
    ListNode<Process>* next = table.first();
    long long time = 0;
    int finished = 0;
    int total = table.size();

    while (finished < total) {
        while (next != nullptr && next->data.arrival <= time) {
            ready.push(HeapItem(next->data.burst, next->data.arrival, next->data.pid));
            next = next->next;
        }
        if (ready.isEmpty()) {
            if (next == nullptr) break;
            gantt.add(IDLE_PID, time, next->data.arrival);
            time = next->data.arrival;
            continue;
        }
        HeapItem item;
        ready.pop(item);                    // shortest burst
        Process* p = table.find(item.pid);
        runSlice(p, time, p->remaining, gantt);
        finished++;
    }
}

// ===========================================================================
// Priority scheduling with aging (non-preemptive)
// Ready structure: MinHeap with key = current priority (0 = most important).
// Aging: for every 'agingInterval' time units a process has waited, its
// priority number goes down by 1 (but not below 0). Because the algorithm is
// non-preemptive, priorities only matter when the CPU becomes free, so the
// aged priority of every waiting process is recalculated at that moment:
//     aged = priority - (time - arrival) / agingInterval
// then the heap is rebuilt in O(n). agingInterval = 0 turns aging off.
// ===========================================================================
void Scheduler::runPriority(ProcessTable& table, GanttChart& gantt, int agingInterval) {
    table.resetRuntime();
    gantt.clear();
    MinHeap<HeapItem> ready;
    ListNode<Process>* next = table.first();
    long long time = 0;
    int finished = 0;
    int total = table.size();

    while (finished < total) {
        while (next != nullptr && next->data.arrival <= time) {
            ready.push(HeapItem(next->data.priority, next->data.arrival, next->data.pid));
            next = next->next;
        }
        if (ready.isEmpty()) {
            if (next == nullptr) break;
            gantt.add(IDLE_PID, time, next->data.arrival);
            time = next->data.arrival;
            continue;
        }

        // AGING: update the priority of every waiting process.
        if (agingInterval > 0) {
            for (int i = 0; i < ready.size(); i++) {
                HeapItem& item = ready.at(i);
                Process* waitingProcess = table.find(item.pid);
                long long waited = time - waitingProcess->arrival;
                long long aged = waitingProcess->priority - waited / agingInterval;
                if (aged < 0) aged = 0;
                item.key = aged;
            }
            ready.rebuild();
        }

        HeapItem item;
        ready.pop(item);                    // highest priority (smallest number)
        Process* p = table.find(item.pid);
        runSlice(p, time, p->remaining, gantt);
        finished++;
    }
}

// ===========================================================================
// MLFQ - Multilevel Feedback Queue
// 'levels' queues (at least 3). Level 0 has quantum = baseQuantum, every
// lower level doubles it, and the last level is FCFS (runs to completion).
// Rules:
//   - New processes enter level 0.
//   - The CPU always serves the highest (lowest-numbered) non-empty level.
//   - A process that uses its whole quantum moves down one level.
//   - A process running on a lower level is preempted when a new process
//     arrives (new processes always go to level 0, which is higher). It
//     stays on its level and goes to the back of that queue.
//   - Every boostPeriod time units, every waiting process is moved back to
//     level 0 so long jobs cannot starve (0 = no boost).
// ===========================================================================
void Scheduler::runMLFQ(ProcessTable& table, GanttChart& gantt,
                        int levels, int baseQuantum, int boostPeriod) {
    table.resetRuntime();
    gantt.clear();
    if (levels < 3) levels = 3;
    if (baseQuantum < 1) baseQuantum = 1;

    Queue<int>* queue = new Queue<int>[levels];
    long long* quantum = new long long[levels];
    for (int l = 0; l < levels; l++) {
        quantum[l] = (l == levels - 1) ? 0 : (long long)baseQuantum << l;   // 0 = FCFS
    }

    ListNode<Process>* next = table.first();
    long long time = 0;
    int finished = 0;
    int total = table.size();

    while (finished < total) {
        while (next != nullptr && next->data.arrival <= time) {
            queue[0].enqueue(next->data.pid);
            next = next->next;
        }

        // Find the highest non-empty level.
        int level = -1;
        for (int l = 0; l < levels; l++) {
            if (!queue[l].isEmpty()) { level = l; break; }
        }
        if (level == -1) {
            if (next == nullptr) break;
            gantt.add(IDLE_PID, time, next->data.arrival);
            time = next->data.arrival;
            continue;
        }

        int pid;
        queue[level].dequeue(pid);
        Process* p = table.find(pid);

        long long slice = p->remaining;
        if (quantum[level] > 0 && quantum[level] < slice) slice = quantum[level];
        bool usedFullQuantum = (quantum[level] > 0 && slice == quantum[level]);

        // A lower-level process is interrupted when a new process arrives.
        bool preemptedByArrival = false;
        if (level > 0 && next != nullptr && next->data.arrival < time + slice) {
            slice = next->data.arrival - time;    // always >= 1
            preemptedByArrival = true;
            usedFullQuantum = false;
        }

        long long sliceStart = time;
        runSlice(p, time, slice, gantt);

        while (next != nullptr && next->data.arrival <= time) {
            queue[0].enqueue(next->data.pid);
            next = next->next;
        }

        if (p->remaining == 0) {
            finished++;
        } else if (usedFullQuantum && !preemptedByArrival) {
            if (p->level < levels - 1) p->level++;   // demote
            queue[p->level].enqueue(pid);
        } else {
            queue[p->level].enqueue(pid);            // keep its level
        }

        // Priority boost when a multiple of boostPeriod was passed during this slice.
        if (boostPeriod > 0 && sliceStart / boostPeriod != time / boostPeriod) {
            for (int l = 1; l < levels; l++) {
                int movedPid;
                while (queue[l].dequeue(movedPid)) {
                    table.find(movedPid)->level = 0;
                    queue[0].enqueue(movedPid);
                }
            }
        }
    }

    delete[] queue;
    delete[] quantum;
}

// ===========================================================================
// Metrics
// ===========================================================================
SimResult Scheduler::computeMetrics(const std::string& name, const ProcessTable& table,
                                    const GanttChart& gantt) {
    SimResult r;
    r.name = name;
    r.processCount = table.size();
    r.avgWaiting = r.avgTurnaround = r.avgResponse = 0;
    r.maxWaiting = 0;
    r.contextSwitches = gantt.contextSwitches();
    r.cpuUtilization = 0;
    r.makespan = 0;
    r.runTimeMs = 0;
    r.allFinished = true;
    if (table.isEmpty()) return r;

    long long sumWT = 0, sumTAT = 0, sumRT = 0;
    long long firstArrival = table.first()->data.arrival;
    for (ListNode<Process>* n = table.first(); n != nullptr; n = n->next) {
        const Process& p = n->data;
        if (p.finishTime < 0) { r.allFinished = false; continue; }
        sumWT += p.waiting();
        sumTAT += p.turnaround();
        sumRT += p.response();
        if (p.waiting() > r.maxWaiting) r.maxWaiting = p.waiting();
        if (p.finishTime > r.makespan) r.makespan = p.finishTime;
    }
    int n = table.size();
    r.avgWaiting = (double)sumWT / n;
    r.avgTurnaround = (double)sumTAT / n;
    r.avgResponse = (double)sumRT / n;
    long long span = r.makespan - firstArrival;
    if (span > 0) r.cpuUtilization = 100.0 * gantt.busyTime() / span;
    return r;
}

std::string Scheduler::algorithmName(int which, const Settings& s) {
    switch (which) {
        case 0: return "FCFS";
        case 1: return "Round Robin (q=" + std::to_string(s.rrQuantum) + ")";
        case 2: return "SJF";
        case 3: return "Priority (no aging)";
        case 4: return "Priority + aging (" + std::to_string(s.agingInterval) + ")";
        case 5: return "MLFQ (" + std::to_string(s.mlfqLevels) + " levels)";
    }
    return "Unknown";
}

SimResult Scheduler::runAlgorithm(int which, ProcessTable& table, GanttChart& gantt,
                                  const Settings& s) {
    std::clock_t begin = std::clock();
    switch (which) {
        case 0: runFCFS(table, gantt); break;
        case 1: runRoundRobin(table, gantt, s.rrQuantum); break;
        case 2: runSJF(table, gantt); break;
        case 3: runPriority(table, gantt, 0); break;
        case 4: runPriority(table, gantt, s.agingInterval); break;
        case 5: runMLFQ(table, gantt, s.mlfqLevels, s.mlfqBaseQuantum, s.boostPeriod); break;
    }
    std::clock_t end = std::clock();
    SimResult r = computeMetrics(algorithmName(which, s), table, gantt);
    r.runTimeMs = 1000.0 * (double)(end - begin) / CLOCKS_PER_SEC;
    return r;
}
