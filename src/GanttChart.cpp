#include "GanttChart.h"
#include "Format.h"

void GanttChart::clear() { blocks.clear(); }

// Adds a block. If the same process continues right after its last block,
// the last block is simply made longer.
void GanttChart::add(int pid, long long start, long long end) {
    if (end <= start) return;
    ListNode<GanttBlock>* last = blocks.getTail();
    if (last != nullptr && last->data.pid == pid && last->data.end == start) {
        last->data.end = end;
        return;
    }
    GanttBlock block;
    block.pid = pid;
    block.start = start;
    block.end = end;
    blocks.pushBack(block);
}

int GanttChart::blockCount() const { return blocks.size(); }

ListNode<GanttBlock>* GanttChart::first() const { return blocks.getHead(); }

// A switch is counted when the CPU starts a process different from the
// previous process it ran (idle time in between is ignored).
int GanttChart::contextSwitches() const {
    int switches = 0;
    int lastPid = IDLE_PID;
    for (ListNode<GanttBlock>* n = blocks.getHead(); n != nullptr; n = n->next) {
        if (n->data.pid == IDLE_PID) continue;
        if (lastPid != IDLE_PID && n->data.pid != lastPid) switches++;
        lastPid = n->data.pid;
    }
    return switches;
}

long long GanttChart::busyTime() const {
    long long total = 0;
    for (ListNode<GanttBlock>* n = blocks.getHead(); n != nullptr; n = n->next) {
        if (n->data.pid != IDLE_PID) total += n->data.end - n->data.start;
    }
    return total;
}

bool GanttChart::isContinuous() const {
    ListNode<GanttBlock>* n = blocks.getHead();
    if (n == nullptr) return true;
    if (n->data.start != 0) return false;
    while (n->next != nullptr) {
        if (n->next->data.start != n->data.end) return false;
        n = n->next;
    }
    return true;
}

// Example output:
// +------+------+------+
// |  P1  | IDLE |  P2  |
// +------+------+------+
// 0      8      10     14
void GanttChart::print(std::ostream& out, int maxBlocks) const {
    if (blocks.isEmpty()) {
        out << "(Gantt chart is empty)\n";
        return;
    }
    const int MAX_WIDTH = 78;
    int printed = 0;
    ListNode<GanttBlock>* n = blocks.getHead();

    while (n != nullptr && printed < maxBlocks) {
        // Build one row of the chart.
        std::string border = "+", names = "|", times = "";
        int rowWidth = 1;
        long long rowEnd = 0;
        while (n != nullptr && printed < maxBlocks) {
            std::string label = (n->data.pid == IDLE_PID) ? "IDLE" : "P" + std::to_string(n->data.pid);
            std::string startText = std::to_string(n->data.start);
            int width = (int)label.size();
            if ((int)startText.size() > width) width = (int)startText.size();
            width += 2;
            if (width < 6) width = 6;
            if (rowWidth + width + 1 > MAX_WIDTH && rowWidth > 1) break;   // start a new row

            border += repeatChar('-', width) + "+";
            names += centerText(label, width) + "|";
            times += padRight(startText, width + 1);
            rowWidth += width + 1;
            rowEnd = n->data.end;
            printed++;
            n = n->next;
        }
        times += std::to_string(rowEnd);
        out << border << "\n" << names << "\n" << border << "\n" << times << "\n";
    }
    if (n != nullptr) {
        out << "... (" << (blocks.size() - printed) << " more blocks, full chart saved in "
            << "data/last_run_report.txt)\n";
    }
}
