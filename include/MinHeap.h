#pragma once

struct HeapItem {
    double priority;
    int node;

    HeapItem() {
        priority = 0;
        node = -1;
    }
};

class MinHeap {
private:
    HeapItem* items;
    int count;
    int capacity;

    void grow() {
        capacity = capacity * 2;
        HeapItem* bigger = new HeapItem[capacity];
        for (int i = 0; i < count; i++) {
            bigger[i] = items[i];
        }
        delete[] items;
        items = bigger;
    }

    void swapItems(int a, int b) {
        HeapItem temp = items[a];
        items[a] = items[b];
        items[b] = temp;
    }

    void moveUp(int index) {
        while (index > 0) {
            int parent = (index - 1) / 2;
            if (items[parent].priority <= items[index].priority) {
                break;
            }
            swapItems(parent, index);
            index = parent;
        }
    }

    void moveDown(int index) {
        while (true) {
            int left = 2 * index + 1;
            int right = 2 * index + 2;
            int smallest = index;
            if (left < count && items[left].priority < items[smallest].priority) {
                smallest = left;
            }
            if (right < count && items[right].priority < items[smallest].priority) {
                smallest = right;
            }
            if (smallest == index) {
                break;
            }
            swapItems(index, smallest);
            index = smallest;
        }
    }

    void copyFrom(const MinHeap& other) {
        capacity = other.capacity;
        count = other.count;
        items = new HeapItem[capacity];
        for (int i = 0; i < count; i++) {
            items[i] = other.items[i];
        }
    }

public:
    MinHeap(int startSize = 64) {
        if (startSize < 1) {
            startSize = 1;
        }
        capacity = startSize;
        count = 0;
        items = new HeapItem[capacity];
    }

    MinHeap(const MinHeap& other) {
        copyFrom(other);
    }

    MinHeap& operator=(const MinHeap& other) {
        if (this != &other) {
            delete[] items;
            copyFrom(other);
        }
        return *this;
    }

    ~MinHeap() {
        delete[] items;
    }

    void push(double priority, int node) {
        if (count == capacity) {
            grow();
        }
        int index = count;
        count++;
        items[index].priority = priority;
        items[index].node = node;
        moveUp(index);
    }

    bool pop(HeapItem& result) {
        if (count == 0) {
            return false;
        }
        result = items[0];
        count--;
        items[0] = items[count];
        moveDown(0);
        return true;
    }

    bool peek(HeapItem& result) const {
        if (count == 0) {
            return false;
        }
        result = items[0];
        return true;
    }

    bool isEmpty() const {
        return count == 0;
    }

    int size() const {
        return count;
    }

    void clear() {
        count = 0;
    }
};
