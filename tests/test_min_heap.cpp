#include <iostream>
#include <string>
#include "MinHeap.h"
using namespace std;

int failures = 0;

void check(bool ok, string name) {
    if (!ok) {
        cout << "FAILED: " << name << endl;
        failures++;
    }
}

void testSortedOutput() {
    MinHeap heap;
    check(heap.isEmpty(), "new heap is empty");

    double values[] = {5, 3, 8, 1, 9, 2, 7, 4, 6, 0};
    for (int i = 0; i < 10; i++) {
        heap.push(values[i], i);
    }
    check(heap.size() == 10, "ten items inside");

    HeapItem item;
    bool inOrder = true;
    for (int expected = 0; expected < 10; expected++) {
        if (!heap.pop(item) || item.priority != expected) {
            inOrder = false;
        }
    }
    check(inOrder, "items come out smallest first");
    check(heap.isEmpty(), "empty after popping everything");
}

void testNodesTravelWithPriorities() {
    MinHeap heap;
    heap.push(30.5, 3);
    heap.push(10.5, 1);
    heap.push(20.5, 2);

    HeapItem item;
    check(heap.pop(item) && item.node == 1 && item.priority == 10.5, "smallest has node 1");
    check(heap.pop(item) && item.node == 2 && item.priority == 20.5, "next has node 2");
    check(heap.pop(item) && item.node == 3 && item.priority == 30.5, "last has node 3");
}

void testPeek() {
    MinHeap heap;
    heap.push(4, 40);
    heap.push(2, 20);
    heap.push(3, 30);

    HeapItem item;
    check(heap.peek(item) && item.node == 20, "peek shows the smallest");
    check(heap.size() == 3, "peek does not remove");
}

void testEmpty() {
    MinHeap heap;
    HeapItem item;
    check(!heap.pop(item), "pop on empty fails");
    check(!heap.peek(item), "peek on empty fails");

    heap.push(1, 1);
    heap.pop(item);
    check(!heap.pop(item), "pop fails again after emptying");
    heap.push(2, 2);
    check(heap.pop(item) && item.node == 2, "works after being emptied");
}

void testDuplicatesAndNegatives() {
    MinHeap heap;
    heap.push(2, 1);
    heap.push(2, 2);
    heap.push(2, 3);
    heap.push(-5, 4);
    heap.push(0, 5);

    HeapItem item;
    check(heap.pop(item) && item.priority == -5 && item.node == 4, "negative priority first");
    check(heap.pop(item) && item.priority == 0, "then zero");

    int seen = 0;
    bool allTwo = true;
    while (heap.pop(item)) {
        seen++;
        if (item.priority != 2) {
            allTwo = false;
        }
    }
    check(seen == 3 && allTwo, "the three equal priorities all come out");
}

void testClear() {
    MinHeap heap(4);
    heap.push(1, 1);
    heap.push(2, 2);
    heap.clear();
    check(heap.isEmpty(), "clear empties the heap");

    heap.push(9, 9);
    HeapItem item;
    check(heap.pop(item) && item.node == 9, "heap works after clear");
}

void testGrow() {
    MinHeap heap(2);
    int n = 100000;
    for (int i = 0; i < n; i++) {
        heap.push((i * 7919) % 100003, i);
    }
    check(heap.size() == n, "100000 items inside");

    HeapItem item;
    double last = -1;
    bool inOrder = true;
    int popped = 0;
    while (heap.pop(item)) {
        if (item.priority < last) {
            inOrder = false;
        }
        last = item.priority;
        popped++;
    }
    check(inOrder, "everything comes out in order");
    check(popped == n, "nothing is lost");
}

void testAgainstSimpleArray() {
    MinHeap heap(4);
    double reference[2000];
    int referenceCount = 0;
    long long seed = 12345;
    bool allMatch = true;
    HeapItem item;

    for (int step = 0; step < 20000; step++) {
        seed = (seed * 1103515245LL + 12345) % 2147483648LL;
        bool doPush = (seed % 3 != 0) || referenceCount == 0;
        if (referenceCount >= 1900) {
            doPush = false;
        }

        if (doPush) {
            double priority = (seed % 1000) / 10.0;
            heap.push(priority, step);
            reference[referenceCount] = priority;
            referenceCount++;
        } else {
            int smallestAt = 0;
            for (int i = 1; i < referenceCount; i++) {
                if (reference[i] < reference[smallestAt]) {
                    smallestAt = i;
                }
            }
            bool popped = heap.pop(item);
            if (!popped || item.priority != reference[smallestAt]) {
                allMatch = false;
            }
            reference[smallestAt] = reference[referenceCount - 1];
            referenceCount--;
        }
        if (heap.size() != referenceCount) {
            allMatch = false;
        }
    }
    check(allMatch, "gives the same answers as a plain array search");
}

void testCopy() {
    MinHeap a;
    a.push(5, 5);
    a.push(1, 1);
    a.push(3, 3);

    MinHeap b = a;
    b.push(0, 0);
    check(a.size() == 3, "original not changed by copy");
    check(b.size() == 4, "copy has the extra item");

    HeapItem item;
    check(b.pop(item) && item.node == 0, "copy gives its new smallest");
    check(b.pop(item) && item.node == 1, "copy then gives the old smallest");

    MinHeap c;
    c.push(99, 99);
    c = a;
    check(c.size() == 3, "assignment replaces the old items");
    check(c.pop(item) && item.node == 1, "assigned copy gives the smallest");

    MinHeap& same = c;
    c = same;
    check(c.size() == 2, "self assignment is fine");
}

int main() {
    testSortedOutput();
    testNodesTravelWithPriorities();
    testPeek();
    testEmpty();
    testDuplicatesAndNegatives();
    testClear();
    testGrow();
    testAgainstSimpleArray();
    testCopy();

    if (failures == 0) {
        cout << "test_min_heap: all passed" << endl;
        return 0;
    }
    cout << "test_min_heap: " << failures << " failed" << endl;
    return 1;
}
