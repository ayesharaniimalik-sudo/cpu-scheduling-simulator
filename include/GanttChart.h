#ifndef GANTT_CHART_H
#define GANTT_CHART_H

#include <iostream>
#include "LinkedList.h"

const int IDLE_PID = -1;   // PID used for time when the CPU is idle

struct GanttBlock {
    int pid;          // process ID or IDLE_PID
    long long start;
    long long end;
};

// ---------------------------------------------------------------------------
// GanttChart
// Records which process used the CPU and when, as a linked list of blocks.
// A new piece of time for the same process right after its last block is
// merged into that block, so the chart stays short.
// ---------------------------------------------------------------------------
class GanttChart {
private:
    LinkedList<GanttBlock> blocks;

public:
    void clear();
    void add(int pid, long long start, long long end);

    int blockCount() const;
    int contextSwitches() const;   // times the CPU changed to a different process
    long long busyTime() const;    // total non-idle time
    bool isContinuous() const;     // every block starts where the previous one ended
    ListNode<GanttBlock>* first() const;

    // Prints the first maxBlocks blocks, wrapping rows to fit an 80-column console.
    void print(std::ostream& out, int maxBlocks) const;
};

#endif
