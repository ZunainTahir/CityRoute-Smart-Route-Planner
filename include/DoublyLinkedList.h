#pragma once

template <typename T>
class DoublyLinkedList {
public:
    struct ListNode {
        T data;
        ListNode* prev;
        ListNode* next;

        ListNode(T value) {
            data = value;
            prev = nullptr;
            next = nullptr;
        }
    };

private:
    ListNode* head;
    ListNode* tail;
    int count;

    ListNode* nodeAt(int index) const {
        ListNode* current;
        if (index < count / 2) {
            current = head;
            for (int i = 0; i < index; i++) {
                current = current->next;
            }
        } else {
            current = tail;
            for (int i = count - 1; i > index; i--) {
                current = current->prev;
            }
        }
        return current;
    }

    void unlinkNode(ListNode* node) {
        if (node->prev != nullptr) {
            node->prev->next = node->next;
        } else {
            head = node->next;
        }
        if (node->next != nullptr) {
            node->next->prev = node->prev;
        } else {
            tail = node->prev;
        }
        node->prev = nullptr;
        node->next = nullptr;
        count--;
    }

    void linkNodeAt(ListNode* node, int index) {
        if (count == 0) {
            head = node;
            tail = node;
        } else if (index == 0) {
            node->next = head;
            head->prev = node;
            head = node;
        } else if (index == count) {
            node->prev = tail;
            tail->next = node;
            tail = node;
        } else {
            ListNode* after = nodeAt(index);
            ListNode* before = after->prev;
            before->next = node;
            node->prev = before;
            node->next = after;
            after->prev = node;
        }
        count++;
    }

    void copyFrom(const DoublyLinkedList& other) {
        ListNode* current = other.head;
        while (current != nullptr) {
            pushBack(current->data);
            current = current->next;
        }
    }

public:
    DoublyLinkedList() {
        head = nullptr;
        tail = nullptr;
        count = 0;
    }

    DoublyLinkedList(const DoublyLinkedList& other) {
        head = nullptr;
        tail = nullptr;
        count = 0;
        copyFrom(other);
    }

    DoublyLinkedList& operator=(const DoublyLinkedList& other) {
        if (this != &other) {
            clear();
            copyFrom(other);
        }
        return *this;
    }

    ~DoublyLinkedList() {
        clear();
    }

    void pushFront(T value) {
        linkNodeAt(new ListNode(value), 0);
    }

    void pushBack(T value) {
        linkNodeAt(new ListNode(value), count);
    }

    bool insertAt(int index, T value) {
        if (index < 0 || index > count) {
            return false;
        }
        linkNodeAt(new ListNode(value), index);
        return true;
    }

    bool popFront(T& value) {
        if (head == nullptr) {
            return false;
        }
        ListNode* node = head;
        value = node->data;
        unlinkNode(node);
        delete node;
        return true;
    }

    bool popBack(T& value) {
        if (tail == nullptr) {
            return false;
        }
        ListNode* node = tail;
        value = node->data;
        unlinkNode(node);
        delete node;
        return true;
    }

    bool removeAt(int index) {
        if (index < 0 || index >= count) {
            return false;
        }
        ListNode* node = nodeAt(index);
        unlinkNode(node);
        delete node;
        return true;
    }

    bool moveItem(int from, int to) {
        if (from < 0 || from >= count || to < 0 || to >= count) {
            return false;
        }
        if (from == to) {
            return true;
        }
        ListNode* node = nodeAt(from);
        unlinkNode(node);
        linkNodeAt(node, to);
        return true;
    }

    T* front() const {
        if (head == nullptr) {
            return nullptr;
        }
        return &head->data;
    }

    T* back() const {
        if (tail == nullptr) {
            return nullptr;
        }
        return &tail->data;
    }

    T* at(int index) const {
        if (index < 0 || index >= count) {
            return nullptr;
        }
        return &nodeAt(index)->data;
    }

    bool contains(T value) const {
        ListNode* current = head;
        while (current != nullptr) {
            if (current->data == value) {
                return true;
            }
            current = current->next;
        }
        return false;
    }

    void reverse() {
        ListNode* current = head;
        while (current != nullptr) {
            ListNode* nextNode = current->next;
            current->next = current->prev;
            current->prev = nextNode;
            current = nextNode;
        }
        ListNode* temp = head;
        head = tail;
        tail = temp;
    }

    void clear() {
        ListNode* current = head;
        while (current != nullptr) {
            ListNode* nextNode = current->next;
            delete current;
            current = nextNode;
        }
        head = nullptr;
        tail = nullptr;
        count = 0;
    }

    ListNode* getHead() const {
        return head;
    }

    ListNode* getTail() const {
        return tail;
    }

    int size() const {
        return count;
    }

    bool isEmpty() const {
        return count == 0;
    }
};
