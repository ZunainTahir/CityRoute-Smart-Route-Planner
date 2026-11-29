#pragma once

template <typename T>
class ArrayQueue {
private:
    T* data;
    int front;
    int count;
    int capacity;

    void grow() {
        int newCapacity = capacity * 2;
        T* bigger = new T[newCapacity];
        for (int i = 0; i < count; i++) {
            bigger[i] = data[(front + i) % capacity];
        }
        delete[] data;
        data = bigger;
        front = 0;
        capacity = newCapacity;
    }

    void copyFrom(const ArrayQueue& other) {
        capacity = other.capacity;
        count = other.count;
        front = 0;
        data = new T[capacity];
        for (int i = 0; i < count; i++) {
            data[i] = other.data[(other.front + i) % other.capacity];
        }
    }

public:
    ArrayQueue(int startSize = 16) {
        if (startSize < 1) {
            startSize = 1;
        }
        capacity = startSize;
        front = 0;
        count = 0;
        data = new T[capacity];
    }

    ArrayQueue(const ArrayQueue& other) {
        copyFrom(other);
    }

    ArrayQueue& operator=(const ArrayQueue& other) {
        if (this != &other) {
            delete[] data;
            copyFrom(other);
        }
        return *this;
    }

    ~ArrayQueue() {
        delete[] data;
    }

    void enqueue(T value) {
        if (count == capacity) {
            grow();
        }
        int back = (front + count) % capacity;
        data[back] = value;
        count++;
    }

    bool dequeue(T& value) {
        if (count == 0) {
            return false;
        }
        value = data[front];
        front = (front + 1) % capacity;
        count--;
        return true;
    }

    bool peek(T& value) const {
        if (count == 0) {
            return false;
        }
        value = data[front];
        return true;
    }

    bool isEmpty() const {
        return count == 0;
    }

    int size() const {
        return count;
    }

    void clear() {
        front = 0;
        count = 0;
    }
};
