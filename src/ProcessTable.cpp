#include "ProcessTable.h"

// Order of the list: earlier arrival first; same arrival -> smaller PID first.
bool ProcessTable::arrivesBefore(const Process& a, const Process& b) {
    if (a.arrival != b.arrival) return a.arrival < b.arrival;
    return a.pid < b.pid;
}

ProcessTable::ProcessTable() : index(101) {}

bool ProcessTable::validate(const Process& p, std::string& error) {
    if (p.pid < 1 || p.pid > MAX_PID) {
        error = "PID must be between 1 and " + std::to_string(MAX_PID);
        return false;
    }
    if (p.arrival < 0 || p.arrival > MAX_ARRIVAL) {
        error = "arrival time must be between 0 and " + std::to_string(MAX_ARRIVAL);
        return false;
    }
    if (p.burst < 1 || p.burst > MAX_BURST) {
        error = "burst time must be between 1 and " + std::to_string(MAX_BURST);
        return false;
    }
    if (p.priority < 0 || p.priority > MAX_PRIORITY) {
        error = "priority must be between 0 and " + std::to_string(MAX_PRIORITY);
        return false;
    }
    return true;
}

// O(1) average for the duplicate check, O(1) for in-order arrivals, O(n) worst case.
bool ProcessTable::add(const Process& p, std::string& error) {
    if (!validate(p, error)) return false;
    if (index.contains(p.pid)) {
        error = "PID " + std::to_string(p.pid) + " already exists";
        return false;
    }
    ListNode<Process>* node = list.insertSorted(p, arrivesBefore);
    node->data.resetRuntime();
    index.insert(p.pid, node);
    return true;
}

// O(1) to find the node through the hash table, O(n) to unlink it from the list.
bool ProcessTable::remove(int pid) {
    ListNode<Process>** slot = index.find(pid);
    if (slot == nullptr) return false;
    ListNode<Process>* node = *slot;
    index.remove(pid);
    return list.removeNode(node);
}

Process* ProcessTable::find(int pid) const {
    ListNode<Process>** slot = index.find(pid);
    if (slot == nullptr) return nullptr;
    return &((*slot)->data);
}

ListNode<Process>* ProcessTable::first() const { return list.getHead(); }
int ProcessTable::size() const { return list.size(); }
bool ProcessTable::isEmpty() const { return list.isEmpty(); }

void ProcessTable::clear() {
    index.clear();
    list.clear();
}

void ProcessTable::resetRuntime() {
    for (ListNode<Process>* n = list.getHead(); n != nullptr; n = n->next) {
        n->data.resetRuntime();
    }
}

long long ProcessTable::totalBurst() const {
    long long total = 0;
    for (ListNode<Process>* n = list.getHead(); n != nullptr; n = n->next) {
        total += n->data.burst;
    }
    return total;
}
