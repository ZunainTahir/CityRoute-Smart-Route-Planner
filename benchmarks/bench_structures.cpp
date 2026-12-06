#include <iostream>
#include <fstream>
#include <string>
#include <ctime>
#include "ArrayStack.h"
#include "LinkedStack.h"
#include "ArrayQueue.h"
#include "LinkedQueue.h"
using namespace std;

double toMs(clock_t start, clock_t end, int repeats) {
    return (end - start) * 1000.0 / CLOCKS_PER_SEC / repeats;
}

template <typename StackType>
double timeStackPushPop(int n, int repeats, long long& checksum) {
    clock_t start = clock();
    for (int r = 0; r < repeats; r++) {
        StackType stack;
        for (int i = 0; i < n; i++) {
            stack.push(i);
        }
        int value = 0;
        while (stack.pop(value)) {
            checksum += value;
        }
    }
    return toMs(start, clock(), repeats);
}

template <typename StackType>
double timeStackMixed(int n, int repeats, long long& checksum) {
    clock_t start = clock();
    for (int r = 0; r < repeats; r++) {
        StackType stack;
        int value = 0;
        for (int i = 0; i < n; i++) {
            stack.push(i);
            stack.push(i + 1);
            stack.pop(value);
            checksum += value;
        }
        while (stack.pop(value)) {
            checksum += value;
        }
    }
    return toMs(start, clock(), repeats);
}

template <typename QueueType>
double timeQueueFillEmpty(int n, int repeats, long long& checksum) {
    clock_t start = clock();
    for (int r = 0; r < repeats; r++) {
        QueueType queue;
        for (int i = 0; i < n; i++) {
            queue.enqueue(i);
        }
        int value = 0;
        while (queue.dequeue(value)) {
            checksum += value;
        }
    }
    return toMs(start, clock(), repeats);
}

template <typename QueueType>
double timeQueueMixed(int n, int repeats, long long& checksum) {
    clock_t start = clock();
    for (int r = 0; r < repeats; r++) {
        QueueType queue;
        int value = 0;
        for (int i = 0; i < n; i++) {
            queue.enqueue(i);
            queue.enqueue(i + 1);
            queue.dequeue(value);
            checksum += value;
        }
        while (queue.dequeue(value)) {
            checksum += value;
        }
    }
    return toMs(start, clock(), repeats);
}

void printText(string text, int width) {
    cout << text;
    for (int i = text.length(); i < width; i++) {
        cout << ' ';
    }
}

void printNumber(double value, int width) {
    cout.width(width);
    cout << value;
}

bool allResultsMatch = true;

void report(string name, int n, double arrayMs, double linkedMs, long long arraySum, long long linkedSum, ofstream& csv) {
    if (arraySum != linkedSum) {
        allResultsMatch = false;
    }
    double ratio = 0;
    if (arrayMs > 0) {
        ratio = linkedMs / arrayMs;
    }

    printText(name, 34);
    cout.width(10);
    cout << n;
    printNumber(arrayMs, 12);
    printNumber(linkedMs, 12);
    printNumber(ratio, 14);
    cout << endl;

    if (csv.is_open()) {
        csv << name << "," << n << "," << arrayMs << "," << linkedMs << "," << ratio << endl;
    }
}

int main() {
    ofstream csv("docs/structures_benchmark.csv");
    if (csv.is_open()) {
        csv << "test,n,array_ms,linked_ms,linked_over_array" << endl;
    } else {
        cout << "Could not save docs/structures_benchmark.csv, the table is only printed" << endl;
    }

    int sizes[] = {100000, 1000000, 4000000};
    int repeats[] = {20, 5, 1};

    cout << "Array structures against linked structures" << endl;
    cout << "Time in milliseconds for one run, lower is better" << endl << endl;
    cout.setf(ios::fixed);
    cout.precision(3);
    printText("Test", 34);
    cout.width(10);
    cout << "N";
    cout.width(12);
    cout << "Array";
    cout.width(12);
    cout << "Linked";
    cout.width(14);
    cout << "Linked/Array" << endl;

    for (int s = 0; s < 3; s++) {
        int n = sizes[s];
        int r = repeats[s];
        long long arraySum = 0;
        long long linkedSum = 0;
        double arrayMs = 0;
        double linkedMs = 0;

        arraySum = 0;
        linkedSum = 0;
        arrayMs = timeStackPushPop<ArrayStack<int> >(n, r, arraySum);
        linkedMs = timeStackPushPop<LinkedStack<int> >(n, r, linkedSum);
        report("Stack push then pop", n, arrayMs, linkedMs, arraySum, linkedSum, csv);

        arraySum = 0;
        linkedSum = 0;
        arrayMs = timeStackMixed<ArrayStack<int> >(n, r, arraySum);
        linkedMs = timeStackMixed<LinkedStack<int> >(n, r, linkedSum);
        report("Stack push, push, pop", n, arrayMs, linkedMs, arraySum, linkedSum, csv);

        arraySum = 0;
        linkedSum = 0;
        arrayMs = timeQueueFillEmpty<ArrayQueue<int> >(n, r, arraySum);
        linkedMs = timeQueueFillEmpty<LinkedQueue<int> >(n, r, linkedSum);
        report("Queue enqueue then dequeue", n, arrayMs, linkedMs, arraySum, linkedSum, csv);

        arraySum = 0;
        linkedSum = 0;
        arrayMs = timeQueueMixed<ArrayQueue<int> >(n, r, arraySum);
        linkedMs = timeQueueMixed<LinkedQueue<int> >(n, r, linkedSum);
        report("Queue enqueue, enqueue, dequeue", n, arrayMs, linkedMs, arraySum, linkedSum, csv);
    }

    cout << endl;
    if (allResultsMatch) {
        cout << "Both versions gave the same results in every test" << endl;
    } else {
        cout << "WARNING: the array and linked versions gave different results" << endl;
    }
    csv.close();
    return 0;
}
