#ifndef QUEUE_H
#define QUEUE_H

// ---------------------------------------------------------------------------
// Queue<T>  -  FIFO queue built on linked nodes
// Used for: the FCFS ready queue and every level of the MLFQ.
// No size limit; enqueue and dequeue are both O(1).
// ---------------------------------------------------------------------------
template <typename T>
class Queue {
private:
    struct Node {
        T data;
        Node* next;
        Node(const T& value) : data(value), next(nullptr) {}
    };

    Node* front;
    Node* rear;
    int count;

public:
    Queue() : front(nullptr), rear(nullptr), count(0) {}

    ~Queue() { clear(); }

    Queue(const Queue&) = delete;
    Queue& operator=(const Queue&) = delete;

    // Add at the rear. O(1)
    void enqueue(const T& value) {
        Node* node = new Node(value);
        if (rear == nullptr) {
            front = rear = node;
        } else {
            rear->next = node;
            rear = node;
        }
        count++;
    }

    // Remove from the front. Returns false if the queue is empty. O(1)
    bool dequeue(T& out) {
        if (front == nullptr) return false;
        Node* temp = front;
        out = temp->data;
        front = front->next;
        if (front == nullptr) rear = nullptr;
        delete temp;
        count--;
        return true;
    }

    // Look at the front without removing it. O(1)
    bool peek(T& out) const {
        if (front == nullptr) return false;
        out = front->data;
        return true;
    }

    void clear() {
        while (front != nullptr) {
            Node* temp = front;
            front = front->next;
            delete temp;
        }
        rear = nullptr;
        count = 0;
    }

    bool isEmpty() const { return count == 0; }
    int size() const { return count; }
};

#endif
