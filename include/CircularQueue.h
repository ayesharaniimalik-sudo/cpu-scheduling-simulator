#ifndef CIRCULAR_QUEUE_H
#define CIRCULAR_QUEUE_H

// ---------------------------------------------------------------------------
// CircularQueue<T>  -  FIFO queue in a circular (ring) array
// Used for: the Round Robin ready queue.
// front and rear wrap around with % capacity, so space freed at the front
// is reused and nothing is ever shifted. When the array is full it doubles
// its size (elements are copied in queue order, so wrap-around is undone).
// ---------------------------------------------------------------------------
template <typename T>
class CircularQueue {
private:
    T* data;
    int capacity;
    int front;   // index of the first element
    int rear;    // index where the next element will be written
    int count;

    // Double the capacity. O(n), but rare, so enqueue is O(1) amortised.
    void grow() {
        int newCapacity = capacity * 2;
        T* newData = new T[newCapacity];
        for (int i = 0; i < count; i++) {
            newData[i] = data[(front + i) % capacity];
        }
        delete[] data;
        data = newData;
        capacity = newCapacity;
        front = 0;
        rear = count;
    }

public:
    explicit CircularQueue(int initialCapacity = 8)
        : capacity(initialCapacity < 2 ? 2 : initialCapacity), front(0), rear(0), count(0) {
        data = new T[capacity];
    }

    ~CircularQueue() { delete[] data; }

    CircularQueue(const CircularQueue&) = delete;
    CircularQueue& operator=(const CircularQueue&) = delete;

    // Add at the rear. O(1) amortised
    void enqueue(const T& value) {
        if (count == capacity) grow();
        data[rear] = value;
        rear = (rear + 1) % capacity;   // wrap around
        count++;
    }

    // Remove from the front. Returns false if the queue is empty. O(1)
    bool dequeue(T& out) {
        if (count == 0) return false;
        out = data[front];
        front = (front + 1) % capacity; // wrap around
        count--;
        return true;
    }

    bool peek(T& out) const {
        if (count == 0) return false;
        out = data[front];
        return true;
    }

    void clear() {
        front = 0;
        rear = 0;
        count = 0;
    }

    bool isEmpty() const { return count == 0; }
    bool isFull() const { return count == capacity; }
    int size() const { return count; }
    int getCapacity() const { return capacity; }
};

#endif
