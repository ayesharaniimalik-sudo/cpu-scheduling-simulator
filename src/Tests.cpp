#include "Tests.h"
#include "LinkedList.h"
#include "HashTable.h"
#include "Queue.h"
#include "CircularQueue.h"
#include "MinHeap.h"
#include "ProcessTable.h"
#include "GanttChart.h"
#include "Scheduler.h"
#include "FileManager.h"
#include "InputHelper.h"
#include "WorkloadGenerator.h"
#include "Format.h"
#include <cmath>
#include <fstream>

static int testNumber = 0;
static int failures = 0;

// Prints one test line: number, PASS/FAIL, description, expected and actual values.
static void report(std::ostream& out, bool passed, const std::string& name,
                   const std::string& expected, const std::string& actual) {
    testNumber++;
    if (!passed) failures++;
    out << "T" << padRight(std::to_string(testNumber), 3) << (passed ? "PASS  " : "FAIL  ") << name << "\n"
        << "       expected: " << expected << "\n"
        << "       actual  : " << actual << "\n";
}

static bool lessInt(const int& a, const int& b) { return a < b; }

static bool closeTo(double a, double b) { return std::fabs(a - b) < 0.001; }

// The 4-process example used in the proposal and the report.
static void loadExample(ProcessTable& t) {
    std::string e;
    t.add(Process(1, 0, 8, 3), e);
    t.add(Process(2, 1, 4, 1), e);
    t.add(Process(3, 2, 9, 4), e);
    t.add(Process(4, 3, 5, 2), e);
}

static std::string ganttOrder(const GanttChart& g) {
    std::string s = "";
    for (ListNode<GanttBlock>* b = g.first(); b != nullptr; b = b->next) {
        if (!s.empty()) s += " ";
        s += (b->data.pid == IDLE_PID) ? "IDLE" : "P" + std::to_string(b->data.pid);
    }
    return s;
}

static void algorithmTest(std::ostream& out, int which, const std::string& expectedOrder,
                          double expectedWT, double expectedTAT) {
    ProcessTable t;
    GanttChart g;
    Settings s;   // defaults: quantum 4, aging 10, MLFQ 3 levels (4, 8, FCFS)
    loadExample(t);
    SimResult r = Scheduler::runAlgorithm(which, t, g, s);
    std::string actual = ganttOrder(g) + " | WT " + toFixed(r.avgWaiting, 2) + " TAT " + toFixed(r.avgTurnaround, 2);
    std::string expected = expectedOrder + " | WT " + toFixed(expectedWT, 2) + " TAT " + toFixed(expectedTAT, 2);
    report(out, actual == expected && closeTo(r.avgWaiting, expectedWT),
           Scheduler::algorithmName(which, s) + " on the 4-process example", expected, actual);
}

int runAllTests(std::ostream& out) {
    testNumber = 0;
    failures = 0;

    // ---------- 1. Linked list ----------
    {
        LinkedList<int> list;
        bool emptyRemove = list.removeNode(list.getHead());          // remove from empty list
        int values[5] = {30, 10, 50, 20, 40};
        for (int i = 0; i < 5; i++) list.insertSorted(values[i], lessInt);
        std::string order = "";
        for (ListNode<int>* n = list.getHead(); n != nullptr; n = n->next) order += std::to_string(n->data) + " ";
        list.removeNode(list.getHead());                              // delete the head (root)
        list.removeNode(list.getTail());                              // delete the tail
        std::string after = "";
        for (ListNode<int>* n = list.getHead(); n != nullptr; n = n->next) after += std::to_string(n->data) + " ";
        LinkedList<int> single;
        single.pushBack(7);
        single.removeNode(single.getHead());                          // delete the only node
        bool ok = !emptyRemove && order == "10 20 30 40 50 " && after == "20 30 40 "
                  && single.isEmpty() && single.getTail() == nullptr;
        report(out, ok, "Linked list: sorted insert, delete head/tail/only node, empty list",
               "10 20 30 40 50 -> 20 30 40, single list empty",
               trim(order) + " -> " + trim(after) + (single.isEmpty() ? ", single list empty" : ", single list NOT empty"));
    }

    // ---------- 2. Hash table with resizing ----------
    {
        HashTable<int, int> h(11);
        int startCapacity = h.getCapacity();
        for (int k = 1; k <= 10000; k++) h.insert(k, k * 2);
        bool allFound = true;
        for (int k = 1; k <= 10000; k++) {
            int* v = h.find(k);
            if (v == nullptr || *v != k * 2) { allFound = false; break; }
        }
        bool duplicateRejected = !h.insert(5, 99);
        bool missing = h.find(20000) == nullptr;
        bool removed = h.remove(5) && h.find(5) == nullptr && !h.remove(5);
        bool ok = allFound && duplicateRejected && missing && removed && h.size() == 9999 && h.getCapacity() > startCapacity;
        report(out, ok, "Hash table: 10,000 keys, resizing, duplicate, missing key, remove",
               "all found, capacity grew, duplicate rejected, size 9999",
               std::string(allFound ? "all found" : "some missing") + ", capacity " + std::to_string(startCapacity)
               + " -> " + std::to_string(h.getCapacity()) + (duplicateRejected ? ", duplicate rejected" : ", duplicate accepted")
               + ", size " + std::to_string(h.size()));
    }

    // ---------- 3. Queue ----------
    {
        Queue<int> q;
        int x;
        bool emptyFails = !q.dequeue(x);
        for (int i = 1; i <= 5; i++) q.enqueue(i);
        std::string order = "";
        while (q.dequeue(x)) order += std::to_string(x) + " ";
        report(out, emptyFails && order == "1 2 3 4 5 ", "Queue: FIFO order and dequeue on empty queue",
               "1 2 3 4 5, empty dequeue refused",
               trim(order) + (emptyFails ? ", empty dequeue refused" : ", empty dequeue allowed"));
    }

    // ---------- 4. Circular queue wrap-around and growing ----------
    {
        CircularQueue<int> cq(4);
        int x;
        cq.enqueue(1); cq.enqueue(2); cq.enqueue(3);
        cq.dequeue(x); cq.dequeue(x);                  // front moves forward
        cq.enqueue(4); cq.enqueue(5); cq.enqueue(6);   // rear wraps around, queue is full
        cq.enqueue(7);                                 // grows while wrapped
        std::string order = "";
        while (cq.dequeue(x)) order += std::to_string(x) + " ";
        report(out, order == "3 4 5 6 7 " && cq.getCapacity() == 8,
               "Circular queue: wrap-around, then grow while wrapped",
               "3 4 5 6 7, capacity 8", trim(order) + ", capacity " + std::to_string(cq.getCapacity()));
    }

    // ---------- 5. Min-heap ----------
    {
        MinHeap<int> h(2);
        WorkloadGenerator rng(7);
        for (int i = 0; i < 1000; i++) h.push((int)rng.nextInt(100000));
        bool sorted = true;
        int previous = -1, x, popped = 0;
        while (h.pop(x)) {
            if (x < previous) sorted = false;
            previous = x;
            popped++;
        }
        bool emptyFails = !h.pop(x);
        report(out, sorted && popped == 1000 && emptyFails, "Min-heap: 1,000 random pushes come out sorted; pop on empty heap",
               "1000 items in ascending order, empty pop refused",
               std::to_string(popped) + " items, " + (sorted ? "ascending" : "NOT sorted") + (emptyFails ? ", empty pop refused" : ""));
    }

    // ---------- 6-10. Algorithms on the textbook example ----------
    algorithmTest(out, 0, "P1 P2 P3 P4", 8.75, 15.25);
    algorithmTest(out, 1, "P1 P2 P3 P4 P1 P3 P4 P3", 11.75, 18.25);
    algorithmTest(out, 2, "P1 P2 P4 P3", 7.75, 14.25);
    algorithmTest(out, 4, "P1 P2 P4 P3", 7.75, 14.25);
    algorithmTest(out, 5, "P1 P2 P3 P4 P1 P3 P4", 11.75, 18.25);

    // ---------- 11. Idle CPU gap ----------
    {
        ProcessTable t;
        GanttChart g;
        std::string e;
        t.add(Process(1, 0, 2, 0), e);
        t.add(Process(2, 10, 3, 0), e);
        Scheduler::runFCFS(t, g);
        std::string actual = ganttOrder(g) + ", P2 finishes at " + std::to_string(t.find(2)->finishTime);
        report(out, actual == "P1 IDLE P2, P2 finishes at 13", "CPU idle gap between arrivals (FCFS)",
               "P1 IDLE P2, P2 finishes at 13", actual);
    }

    // ---------- 12. Input validation ----------
    {
        long long v;
        bool letters = !parseNumber("abc", v);
        bool empty = !parseNumber("", v);
        bool mixed = !parseNumber("12x", v);
        bool decimal = !parseNumber("3.5", v);
        bool spaces = parseNumber("  42 ", v) && v == 42;
        ProcessTable t;
        std::string e1, e2, e3;
        t.add(Process(1, 0, 5, 1), e1);
        bool duplicate = !t.add(Process(1, 3, 2, 0), e1);
        bool zeroBurst = !t.add(Process(2, 0, 0, 0), e2);
        bool negativeArrival = !t.add(Process(3, -1, 4, 0), e3);
        bool missingDelete = !t.remove(99);
        bool ok = letters && empty && mixed && decimal && spaces && duplicate && zeroBurst && negativeArrival && missingDelete;
        report(out, ok, "Input validation: \"abc\", \"\", \"12x\", \"3.5\", duplicate PID, burst 0, arrival -1, delete missing PID",
               "all rejected, \" 42 \" accepted",
               ok ? "all rejected, \" 42 \" accepted" : "a bad input was accepted");
    }

    // ---------- 13. Invariants on 1,000 generated processes ----------
    ProcessTable big;
    {
        WorkloadGenerator gen(42);
        std::string e;
        for (int pid = 1; pid <= 1000; pid++) big.add(gen.next(pid), e);
        GanttChart g;
        Settings s;
        bool ok = true;
        std::string problem = "none";
        for (int a = 0; a < Scheduler::ALGORITHM_COUNT; a++) {
            SimResult r = Scheduler::runAlgorithm(a, big, g, s);
            if (!r.allFinished) { ok = false; problem = r.name + ": not all finished"; }
            if (g.busyTime() != big.totalBurst()) { ok = false; problem = r.name + ": busy time != total burst"; }
            if (!g.isContinuous()) { ok = false; problem = r.name + ": Gantt chart has gaps or overlaps"; }
            for (ListNode<Process>* n = big.first(); n != nullptr; n = n->next) {
                if (n->data.waiting() < 0 || n->data.startTime < n->data.arrival) {
                    ok = false; problem = r.name + ": negative waiting time";
                }
            }
        }
        report(out, ok && big.size() == 1000,
               "1,000 generated processes, all 6 algorithms: all finish, busy time = sum of bursts, no gaps, WT >= 0",
               "no problems", ok ? "no problems" : problem);
    }

    // ---------- 14. Aging prevents starvation ----------
    {
        GanttChart g;
        Settings s;
        SimResult noAging = Scheduler::runAlgorithm(3, big, g, s);
        SimResult aging = Scheduler::runAlgorithm(4, big, g, s);
        report(out, aging.maxWaiting < noAging.maxWaiting,
               "Aging lowers the maximum waiting time on 1,000 processes",
               "max WT with aging < max WT without aging",
               std::to_string(aging.maxWaiting) + " < " + std::to_string(noAging.maxWaiting));
    }

    // ---------- 15. File save and load ----------
    {
        std::string path = "data/test_roundtrip.csv";
        bool saved = FileManager::saveProcesses(path, big);
        ProcessTable loaded;
        LoadReport rep = FileManager::loadProcesses(path, loaded);
        bool same = saved && rep.loaded == 1000 && loaded.size() == 1000;
        for (ListNode<Process>* n = big.first(); same && n != nullptr; n = n->next) {
            Process* p = loaded.find(n->data.pid);
            if (p == nullptr || p->arrival != n->data.arrival || p->burst != n->data.burst || p->priority != n->data.priority) same = false;
        }
        report(out, same, "Save 1,000 processes to a file and load them back",
               "1000 loaded, identical", std::to_string(rep.loaded) + " loaded, " + (same ? "identical" : "different or file error"));
    }

    // ---------- 16. Loading a messy file ----------
    {
        std::string path = "data/test_messy.csv";
        std::ofstream f(path.c_str());
        f << "Burst Time; Process; Arrival Time\n"   // header in a different order, ';' separator
          << "5; P1; 0\n"
          << "\n"
          << "# a comment line\n"
          << "3; P2; 2\n"
          << "x; P3; 4\n"                             // bad number
          << "4; P1; 6\n"                             // duplicate PID
          << "2; P4\n";                               // missing value
        f.close();
        ProcessTable t;
        LoadReport rep = FileManager::loadProcesses(path, t);
        bool ok = rep.loaded == 2 && rep.skipped == 3 && t.find(2) != nullptr && t.find(2)->burst == 3 && t.find(2)->arrival == 2;
        report(out, ok, "Load a messy file (header in other order, ';', comments, bad/duplicate/missing values)",
               "2 loaded, 3 skipped, P2 burst 3 arrival 2",
               std::to_string(rep.loaded) + " loaded, " + std::to_string(rep.skipped) + " skipped"
               + (t.find(2) ? ", P2 burst " + std::to_string(t.find(2)->burst) + " arrival " + std::to_string(t.find(2)->arrival) : ""));
    }

    out << "\n" << (testNumber - failures) << " of " << testNumber << " tests passed.\n";
    return failures;
}
