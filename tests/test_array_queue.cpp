#include <iostream>
#include <string>
#include "ArrayQueue.h"
using namespace std;

int failures = 0;

void check(bool ok, string name) {
    if (!ok) {
        cout << "FAILED: " << name << endl;
        failures++;
    }
}

void testOrder() {
    ArrayQueue<int> q;
    check(q.isEmpty(), "new queue is empty");

    q.enqueue(1);
    q.enqueue(2);
    q.enqueue(3);
    check(q.size() == 3, "size after 3 enqueues");

    int x = 0;
    check(q.dequeue(x) && x == 1, "first out is 1");
    check(q.dequeue(x) && x == 2, "second out is 2");
    check(q.dequeue(x) && x == 3, "third out is 3");
    check(q.isEmpty(), "empty after taking everything out");
}

void testPeek() {
    ArrayQueue<int> q;
    q.enqueue(7);
    q.enqueue(8);

    int x = 0;
    check(q.peek(x) && x == 7, "peek gives the front");
    check(q.size() == 2, "peek does not remove");
}

void testEmpty() {
    ArrayQueue<int> q;
    int x = 0;
    check(!q.dequeue(x), "dequeue on empty fails");
    check(!q.peek(x), "peek on empty fails");

    q.enqueue(1);
    q.dequeue(x);
    check(!q.dequeue(x), "dequeue fails again after emptying");
    q.enqueue(2);
    check(q.dequeue(x) && x == 2, "works after being emptied");
}

void testWrapAround() {
    ArrayQueue<int> q(4);
    q.enqueue(1);
    q.enqueue(2);
    q.enqueue(3);

    int x = 0;
    q.dequeue(x);
    q.dequeue(x);

    q.enqueue(4);
    q.enqueue(5);
    q.enqueue(6);
    check(q.size() == 4, "queue is full again after wrapping");

    check(q.dequeue(x) && x == 3, "wrapped order 3");
    check(q.dequeue(x) && x == 4, "wrapped order 4");
    check(q.dequeue(x) && x == 5, "wrapped order 5");
    check(q.dequeue(x) && x == 6, "wrapped order 6");
}

void testGrowWhileWrapped() {
    ArrayQueue<int> q(4);
    int x = 0;
    q.enqueue(1);
    q.enqueue(2);
    q.enqueue(3);
    q.dequeue(x);
    q.dequeue(x);
    q.enqueue(4);
    q.enqueue(5);
    q.enqueue(6);

    q.enqueue(7);
    q.enqueue(8);
    check(q.size() == 6, "six items after growing");

    int expected = 3;
    bool inOrder = true;
    while (q.dequeue(x)) {
        if (x != expected) {
            inOrder = false;
        }
        expected++;
    }
    check(inOrder, "order is kept when growing while wrapped");
    check(expected == 9, "all six items came out");
}

void testClear() {
    ArrayQueue<int> q(4);
    q.enqueue(1);
    q.enqueue(2);
    q.clear();
    check(q.isEmpty(), "clear empties the queue");

    q.enqueue(9);
    int x = 0;
    check(q.dequeue(x) && x == 9, "queue works after clear");
}

void testCopy() {
    ArrayQueue<int> a(4);
    int x = 0;
    a.enqueue(1);
    a.enqueue(2);
    a.enqueue(3);
    a.dequeue(x);
    a.dequeue(x);
    a.enqueue(4);
    a.enqueue(5);
    a.enqueue(6);

    ArrayQueue<int> b = a;
    b.enqueue(7);
    check(a.size() == 4, "original not changed by copy");
    check(b.size() == 5, "copy has the extra item");

    int expected = 3;
    bool inOrder = true;
    while (b.dequeue(x)) {
        if (x != expected) {
            inOrder = false;
        }
        expected++;
    }
    check(inOrder, "copy of a wrapped queue keeps the order");

    ArrayQueue<int> c;
    c.enqueue(99);
    c = a;
    check(c.size() == 4, "assignment replaces the old items");
    check(c.dequeue(x) && x == 3, "assigned copy starts with 3");

    ArrayQueue<int>& same = c;
    c = same;
    check(c.size() == 3, "self assignment is fine");
}

void testStrings() {
    ArrayQueue<string> q;
    q.enqueue("Saddar");
    q.enqueue("Blue Area");
    q.enqueue("Faisal Mosque");

    string s;
    check(q.dequeue(s) && s == "Saddar", "first string");
    check(q.dequeue(s) && s == "Blue Area", "second string");
    check(q.dequeue(s) && s == "Faisal Mosque", "third string");
}

void testBigQueue() {
    ArrayQueue<int> q(2);
    int n = 200000;
    for (int i = 0; i < n; i++) {
        q.enqueue(i);
    }
    check(q.size() == n, "size after 200000 enqueues");

    int x = 0;
    bool inOrder = true;
    for (int i = 0; i < n; i++) {
        if (!q.dequeue(x) || x != i) {
            inOrder = false;
        }
    }
    check(inOrder, "everything came out in order");
    check(q.isEmpty(), "empty at the end");
}

void testLongRun() {
    ArrayQueue<int> q(3);
    int x = 0;
    int nextIn = 0;
    int nextOut = 0;
    bool inOrder = true;

    q.enqueue(nextIn++);
    q.enqueue(nextIn++);
    for (int i = 0; i < 100000; i++) {
        q.enqueue(nextIn++);
        if (!q.dequeue(x) || x != nextOut) {
            inOrder = false;
        }
        nextOut++;
    }
    check(inOrder, "order stays right while the queue wraps many times");
    check(q.size() == 2, "two items are still waiting");
}

int main() {
    testOrder();
    testPeek();
    testEmpty();
    testWrapAround();
    testGrowWhileWrapped();
    testClear();
    testCopy();
    testStrings();
    testBigQueue();
    testLongRun();

    if (failures == 0) {
        cout << "test_array_queue: all passed" << endl;
        return 0;
    }
    cout << "test_array_queue: " << failures << " failed" << endl;
    return 1;
}
