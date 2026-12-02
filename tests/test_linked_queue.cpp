#include <iostream>
#include <string>
#include "LinkedQueue.h"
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
    LinkedQueue<int> q;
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
    LinkedQueue<int> q;
    q.enqueue(7);
    q.enqueue(8);

    int x = 0;
    check(q.peek(x) && x == 7, "peek gives the front");
    check(q.size() == 2, "peek does not remove");
}

void testEmpty() {
    LinkedQueue<int> q;
    int x = 0;
    check(!q.dequeue(x), "dequeue on empty fails");
    check(!q.peek(x), "peek on empty fails");

    q.enqueue(1);
    q.dequeue(x);
    check(!q.dequeue(x), "dequeue fails again after emptying");

    q.enqueue(2);
    check(q.dequeue(x) && x == 2, "works after being emptied");
    check(q.size() == 0, "size is 0 again");
}

void testClear() {
    LinkedQueue<int> q;
    q.enqueue(1);
    q.enqueue(2);
    q.clear();
    check(q.isEmpty(), "clear empties the queue");
    check(q.size() == 0, "size is 0 after clear");

    q.enqueue(9);
    int x = 0;
    check(q.dequeue(x) && x == 9, "queue works after clear");
}

void testCopy() {
    LinkedQueue<string> a;
    a.enqueue("Saddar");
    a.enqueue("Blue Area");

    LinkedQueue<string> b = a;
    b.enqueue("Faisal Mosque");
    check(a.size() == 2, "original not changed by copy");
    check(b.size() == 3, "copy has the extra item");

    string s;
    check(b.dequeue(s) && s == "Saddar", "copy keeps the order, first");
    check(b.dequeue(s) && s == "Blue Area", "copy keeps the order, second");
    check(b.dequeue(s) && s == "Faisal Mosque", "copy keeps the order, third");

    LinkedQueue<string> c;
    c.enqueue("old");
    c = a;
    check(c.size() == 2, "assignment replaces the old items");
    check(c.dequeue(s) && s == "Saddar", "assigned copy starts with Saddar");

    LinkedQueue<string>& same = c;
    c = same;
    check(c.size() == 1, "self assignment is fine");
}

void testBigQueue() {
    LinkedQueue<int> q;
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

void testSameAsArrayQueue() {
    LinkedQueue<int> linked;
    ArrayQueue<int> array(3);
    bool same = true;
    int a = 0;
    int b = 0;

    for (int i = 0; i < 3000; i++) {
        if (i % 3 == 2 || i % 7 == 0) {
            bool gotA = linked.dequeue(a);
            bool gotB = array.dequeue(b);
            if (gotA != gotB || (gotA && a != b)) {
                same = false;
            }
        } else {
            linked.enqueue(i * 5);
            array.enqueue(i * 5);
        }
        if (linked.size() != array.size()) {
            same = false;
        }
    }
    check(same, "gives the same answers as ArrayQueue");
}

int main() {
    testOrder();
    testPeek();
    testEmpty();
    testClear();
    testCopy();
    testBigQueue();
    testSameAsArrayQueue();

    if (failures == 0) {
        cout << "test_linked_queue: all passed" << endl;
        return 0;
    }
    cout << "test_linked_queue: " << failures << " failed" << endl;
    return 1;
}
