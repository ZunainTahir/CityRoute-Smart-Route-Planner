#pragma once

template <typename T>
class LinkedQueue {
private:
    struct QueueNode {
        T data;
        QueueNode* next;

        QueueNode(T value) {
            data = value;
            next = nullptr;
        }
    };

    QueueNode* head;
    QueueNode* tail;
    int count;

    void copyFrom(const LinkedQueue& other) {
        QueueNode* current = other.head;
        while (current != nullptr) {
            enqueue(current->data);
            current = current->next;
        }
    }

public:
    LinkedQueue() {
        head = nullptr;
        tail = nullptr;
        count = 0;
    }

    LinkedQueue(const LinkedQueue& other) {
        head = nullptr;
        tail = nullptr;
        count = 0;
        copyFrom(other);
    }

    LinkedQueue& operator=(const LinkedQueue& other) {
        if (this != &other) {
            clear();
            copyFrom(other);
        }
        return *this;
    }

    ~LinkedQueue() {
        clear();
    }

    void enqueue(T value) {
        QueueNode* node = new QueueNode(value);
        if (tail == nullptr) {
            head = node;
        } else {
            tail->next = node;
        }
        tail = node;
        count++;
    }

    bool dequeue(T& value) {
        if (head == nullptr) {
            return false;
        }
        QueueNode* old = head;
        value = old->data;
        head = old->next;
        if (head == nullptr) {
            tail = nullptr;
        }
        delete old;
        count--;
        return true;
    }

    bool peek(T& value) const {
        if (head == nullptr) {
            return false;
        }
        value = head->data;
        return true;
    }

    bool isEmpty() const {
        return count == 0;
    }

    int size() const {
        return count;
    }

    void clear() {
        while (head != nullptr) {
            QueueNode* old = head;
            head = head->next;
            delete old;
        }
        tail = nullptr;
        count = 0;
    }
};
