#ifndef MIN_HEAP_H
#define MIN_HEAP_H

// ---------------------------------------------------------------------------
// MinHeap<T>  -  binary min-heap stored in a dynamic array
// Used for: SJF (key = burst time) and Priority scheduling (key = priority).
// The smallest item is always at index 0.
//   parent(i) = (i - 1) / 2     left(i) = 2i + 1     right(i) = 2i + 2
// T must provide operator< .
// To turn this into a MAX-heap, only comesFirst() has to change.
// ---------------------------------------------------------------------------
template <typename T>
class MinHeap {
private:
    T* data;
    int capacity;
    int count;

    // True if a should be nearer the top than b.
    // Min-heap: smaller first.  (For a max-heap: return b < a;)
    bool comesFirst(const T& a, const T& b) const { return a < b; }

    void swapItems(int i, int j) {
        T temp = data[i];
        data[i] = data[j];
        data[j] = temp;
    }

    void grow() {
        int newCapacity = capacity * 2;
        T* newData = new T[newCapacity];
        for (int i = 0; i < count; i++) newData[i] = data[i];
        delete[] data;
        data = newData;
        capacity = newCapacity;
    }

    // Move item i up until its parent is not bigger. O(log n)
    void heapifyUp(int i) {
        while (i > 0) {
            int parent = (i - 1) / 2;
            if (comesFirst(data[i], data[parent])) {
                swapItems(i, parent);
                i = parent;
            } else {
                break;
            }
        }
    }

    // Move item i down until both children are not smaller. O(log n)
    void heapifyDown(int i) {
        while (true) {
            int left = 2 * i + 1;
            int right = 2 * i + 2;
            int best = i;
            if (left < count && comesFirst(data[left], data[best])) best = left;
            if (right < count && comesFirst(data[right], data[best])) best = right;
            if (best == i) break;
            swapItems(i, best);
            i = best;
        }
    }

public:
    explicit MinHeap(int initialCapacity = 16)
        : capacity(initialCapacity < 2 ? 2 : initialCapacity), count(0) {
        data = new T[capacity];
    }

    ~MinHeap() { delete[] data; }

    MinHeap(const MinHeap&) = delete;
    MinHeap& operator=(const MinHeap&) = delete;

    // Add an item. O(log n) (amortised, because of occasional growing)
    void push(const T& value) {
        if (count == capacity) grow();
        data[count] = value;
        heapifyUp(count);
        count++;
    }

    // Remove the smallest item. Returns false if the heap is empty. O(log n)
    bool pop(T& out) {
        if (count == 0) return false;
        out = data[0];
        count--;
        if (count > 0) {
            data[0] = data[count];   // last item goes to the root
            heapifyDown(0);
        }
        return true;
    }

    // Look at the smallest item. O(1)
    bool peek(T& out) const {
        if (count == 0) return false;
        out = data[0];
        return true;
    }

    // Direct access, used by aging to change keys.
    // Call rebuild() after changing keys.
    T& at(int i) { return data[i]; }

    // Restore the heap property for the whole array (Floyd's method). O(n)
    void rebuild() {
        for (int i = count / 2 - 1; i >= 0; i--) heapifyDown(i);
    }

    void clear() { count = 0; }
    bool isEmpty() const { return count == 0; }
    int size() const { return count; }
};

#endif
