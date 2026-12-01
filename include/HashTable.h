#ifndef HASH_TABLE_H
#define HASH_TABLE_H

#include <string>

// ---------------------------------------------------------------------------
// HashTable<K, V>  -  hash table with separate chaining
// Used for: PID -> process lookup in O(1) average time.
// Each bucket holds a small singly linked chain of entries.
// When the table gets more than 75% full it grows to a bigger prime size
// and every entry is moved (rehashing), so chains stay short.
// ---------------------------------------------------------------------------

// Hash functions for the key types we support.
inline unsigned long long hashKey(int key) {
    long long k = key;
    if (k < 0) k = -k;
    return (unsigned long long)k;
}

inline unsigned long long hashKey(const std::string& key) {   // djb2 string hash
    unsigned long long h = 5381;
    for (unsigned int i = 0; i < key.size(); i++) {
        h = h * 33 + (unsigned char)key[i];
    }
    return h;
}

template <typename K, typename V>
class HashTable {
private:
    struct Entry {
        K key;
        V value;
        Entry* next;
        Entry(const K& k, const V& v, Entry* n) : key(k), value(v), next(n) {}
    };

    Entry** buckets;   // dynamic array of chain heads
    int capacity;      // number of buckets (always a prime number)
    int count;         // number of stored keys

    static bool isPrime(int n) {
        if (n < 2) return false;
        for (int d = 2; (long long)d * d <= n; d++) {
            if (n % d == 0) return false;
        }
        return true;
    }

    static int nextPrime(int n) {
        while (!isPrime(n)) n++;
        return n;
    }

    int indexFor(const K& key, int cap) const {
        return (int)(hashKey(key) % (unsigned long long)cap);
    }

    // Grow the bucket array and move every entry to its new bucket. O(n)
    void rehash() {
        int newCapacity = nextPrime(capacity * 2 + 1);
        Entry** newBuckets = new Entry*[newCapacity];
        for (int i = 0; i < newCapacity; i++) newBuckets[i] = nullptr;

        for (int i = 0; i < capacity; i++) {
            Entry* e = buckets[i];
            while (e != nullptr) {
                Entry* nextEntry = e->next;
                int idx = indexFor(e->key, newCapacity);
                e->next = newBuckets[idx];      // move the entry, no copy
                newBuckets[idx] = e;
                e = nextEntry;
            }
        }
        delete[] buckets;
        buckets = newBuckets;
        capacity = newCapacity;
    }

public:
    explicit HashTable(int initialCapacity = 11) : count(0) {
        if (initialCapacity < 3) initialCapacity = 3;
        capacity = nextPrime(initialCapacity);
        buckets = new Entry*[capacity];
        for (int i = 0; i < capacity; i++) buckets[i] = nullptr;
    }

    ~HashTable() {
        clear();
        delete[] buckets;
    }

    HashTable(const HashTable&) = delete;
    HashTable& operator=(const HashTable&) = delete;

    // Insert a new key. Returns false if the key already exists. O(1) average
    bool insert(const K& key, const V& value) {
        if (find(key) != nullptr) return false;
        if ((long long)(count + 1) * 4 > (long long)capacity * 3) {   // load factor > 0.75
            rehash();
        }
        int idx = indexFor(key, capacity);
        buckets[idx] = new Entry(key, value, buckets[idx]);   // add at front of chain
        count++;
        return true;
    }

    // Returns a pointer to the stored value, or nullptr if the key is missing. O(1) average
    V* find(const K& key) const {
        Entry* e = buckets[indexFor(key, capacity)];
        while (e != nullptr) {
            if (e->key == key) return &e->value;
            e = e->next;
        }
        return nullptr;
    }

    bool contains(const K& key) const { return find(key) != nullptr; }

    // Remove a key. Returns false if it was not there. O(1) average
    bool remove(const K& key) {
        int idx = indexFor(key, capacity);
        Entry* e = buckets[idx];
        Entry* previous = nullptr;
        while (e != nullptr) {
            if (e->key == key) {
                if (previous == nullptr) buckets[idx] = e->next;
                else previous->next = e->next;
                delete e;
                count--;
                return true;
            }
            previous = e;
            e = e->next;
        }
        return false;
    }

    // Delete every entry (bucket array is kept). O(n + capacity)
    void clear() {
        for (int i = 0; i < capacity; i++) {
            Entry* e = buckets[i];
            while (e != nullptr) {
                Entry* nextEntry = e->next;
                delete e;
                e = nextEntry;
            }
            buckets[i] = nullptr;
        }
        count = 0;
    }

    int size() const { return count; }
    int getCapacity() const { return capacity; }
    bool isEmpty() const { return count == 0; }
};

#endif
