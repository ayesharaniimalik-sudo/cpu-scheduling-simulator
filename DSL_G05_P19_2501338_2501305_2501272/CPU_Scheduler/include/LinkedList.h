#ifndef LINKED_LIST_H
#define LINKED_LIST_H

// ---------------------------------------------------------------------------
// LinkedList<T>  -  singly linked list
// Used for: the process table (sorted by arrival time) and the Gantt chart.
// Keeps both a head and a tail pointer so adding at the end is O(1).
// ---------------------------------------------------------------------------

template <typename T>
struct ListNode {
    T data;
    ListNode<T>* next;
    ListNode(const T& value) : data(value), next(nullptr) {}
};

template <typename T>
class LinkedList {
private:
    ListNode<T>* head;
    ListNode<T>* tail;
    int count;

public:
    LinkedList() : head(nullptr), tail(nullptr), count(0) {}

    ~LinkedList() { clear(); }

    // Copying is disabled: two lists sharing the same nodes would delete them twice.
    LinkedList(const LinkedList&) = delete;
    LinkedList& operator=(const LinkedList&) = delete;

    // Add at the end. O(1)
    ListNode<T>* pushBack(const T& value) {
        ListNode<T>* node = new ListNode<T>(value);
        if (head == nullptr) {
            head = tail = node;
        } else {
            tail->next = node;
            tail = node;
        }
        count++;
        return node;
    }

    // Add at the front. O(1)
    ListNode<T>* pushFront(const T& value) {
        ListNode<T>* node = new ListNode<T>(value);
        node->next = head;
        head = node;
        if (tail == nullptr) tail = node;
        count++;
        return node;
    }

    // Insert so that the list stays sorted.
    // comesBefore(a, b) must return true when a has to be placed before b.
    // Equal items keep their insertion order.
    // O(n) in general, O(1) when the new item belongs at the end
    // (the usual case, because data files are normally sorted by arrival).
    ListNode<T>* insertSorted(const T& value, bool (*comesBefore)(const T&, const T&)) {
        if (head == nullptr || comesBefore(value, head->data)) {
            return pushFront(value);
        }
        if (!comesBefore(value, tail->data)) {
            return pushBack(value);
        }
        // Somewhere in the middle: find the last node that does not come after value.
        ListNode<T>* current = head;
        while (current->next != nullptr && !comesBefore(value, current->next->data)) {
            current = current->next;
        }
        ListNode<T>* node = new ListNode<T>(value);
        node->next = current->next;
        current->next = node;
        count++;
        return node;
    }

    // Remove a given node from the list. O(n) because a singly linked list
    // has to walk from the head to find the previous node.
    // Handles: empty list, removing the head (root), removing the tail,
    // removing the only node.
    bool removeNode(ListNode<T>* target) {
        if (head == nullptr || target == nullptr) return false;

        if (head == target) {                  // deleting the first node
            head = head->next;
            if (tail == target) tail = nullptr; // it was the only node
            delete target;
            count--;
            return true;
        }

        ListNode<T>* previous = head;
        while (previous->next != nullptr && previous->next != target) {
            previous = previous->next;
        }
        if (previous->next == nullptr) return false;  // node not in this list

        previous->next = target->next;
        if (tail == target) tail = previous;
        delete target;
        count--;
        return true;
    }

    // Delete every node. O(n)
    void clear() {
        while (head != nullptr) {
            ListNode<T>* temp = head;
            head = head->next;
            delete temp;
        }
        tail = nullptr;
        count = 0;
    }

    ListNode<T>* getHead() const { return head; }
    ListNode<T>* getTail() const { return tail; }
    int size() const { return count; }
    bool isEmpty() const { return count == 0; }
};

#endif
