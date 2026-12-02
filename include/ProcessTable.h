#ifndef PROCESS_TABLE_H
#define PROCESS_TABLE_H

#include <string>
#include "Process.h"
#include "LinkedList.h"
#include "HashTable.h"

// ---------------------------------------------------------------------------
// ProcessTable
// Stores every process in a singly linked list sorted by arrival time
// (ties broken by PID). A hash table maps each PID to its list node,
// so finding a process by PID never walks the list.
// ---------------------------------------------------------------------------
class ProcessTable {
private:
    LinkedList<Process> list;                     // owns the processes
    HashTable<int, ListNode<Process>*> index;     // PID -> node in the list

    static bool arrivesBefore(const Process& a, const Process& b);

public:
    // Allowed input ranges (also used by the file loader and the menu).
    static const int MAX_PID = 1000000000;
    static const long long MAX_ARRIVAL = 1000000000LL;
    static const long long MAX_BURST = 1000000LL;
    static const int MAX_PRIORITY = 1000;

    ProcessTable();

    // Checks the ranges of the four input fields. Writes the reason into error.
    static bool validate(const Process& p, std::string& error);

    // Adds a process. Fails (and sets error) on bad values or a duplicate PID.
    bool add(const Process& p, std::string& error);

    // Removes a process by PID. Returns false if the PID does not exist.
    bool remove(int pid);

    // Returns the process with this PID or nullptr. O(1) average.
    Process* find(int pid) const;

    ListNode<Process>* first() const;   // first node (earliest arrival)
    int size() const;
    bool isEmpty() const;
    void clear();
    void resetRuntime();                // prepares every process for a new run
    long long totalBurst() const;
};

#endif
