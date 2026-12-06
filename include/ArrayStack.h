#pragma once

template <typename T>
class ArrayStack {
private:
    T* data;
    int count;
    int capacity;

    void grow() {
        capacity = capacity * 2;
        T* bigger = new T[capacity];
        for (int i = 0; i < count; i++) {
            bigger[i] = data[i];
        }
        delete[] data;
        data = bigger;
    }

public:
    ArrayStack(int startSize = 16) {
        if (startSize < 1) {
            startSize = 1;
        }
        capacity = startSize;
        count = 0;
        data = new T[capacity];
    }

    ArrayStack(const ArrayStack& other) {
        capacity = other.capacity;
        count = other.count;
        data = new T[capacity];
        for (int i = 0; i < count; i++) {
            data[i] = other.data[i];
        }
    }

    ArrayStack& operator=(const ArrayStack& other) {
        if (this == &other) {
            return *this;
        }
        delete[] data;
        capacity = other.capacity;
        count = other.count;
        data = new T[capacity];
        for (int i = 0; i < count; i++) {
            data[i] = other.data[i];
        }
        return *this;
    }

    ~ArrayStack() {
        delete[] data;
    }

    void push(T value) {
        if (count == capacity) {
            grow();
        }
        data[count] = value;
        count++;
    }

    bool pop(T& value) {
        if (count == 0) {
            return false;
        }
        count--;
        value = data[count];
        return true;
    }

    bool peek(T& value) const {
        if (count == 0) {
            return false;
        }
        value = data[count - 1];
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
