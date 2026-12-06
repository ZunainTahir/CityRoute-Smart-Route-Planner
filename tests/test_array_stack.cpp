#include <iostream>
#include <string>
#include "ArrayStack.h"
using namespace std;

int failures = 0;

void check(bool ok, string name) {
    if (!ok) {
        cout << "FAILED: " << name << endl;
        failures++;
    }
}

void testOrder() {
    ArrayStack<int> s;
    check(s.isEmpty(), "new stack is empty");

    s.push(1);
    s.push(2);
    s.push(3);
    check(s.size() == 3, "size after 3 pushes");

    int x = 0;
    check(s.pop(x) && x == 3, "first pop gives 3");
    check(s.pop(x) && x == 2, "second pop gives 2");
    check(s.pop(x) && x == 1, "third pop gives 1");
    check(s.isEmpty(), "empty after popping everything");
}

void testPeek() {
    ArrayStack<int> s;
    s.push(42);

    int x = 0;
    check(s.peek(x) && x == 42, "peek gives top");
    check(s.size() == 1, "peek does not remove");
}

void testGrow() {
    ArrayStack<int> s(2);
    for (int i = 0; i < 1000; i++) {
        s.push(i);
    }
    check(s.size() == 1000, "size after 1000 pushes");

    bool inOrder = true;
    int x = 0;
    for (int i = 999; i >= 0; i--) {
        s.pop(x);
        if (x != i) {
            inOrder = false;
        }
    }
    check(inOrder, "pops come out in reverse order");
}

void testEmpty() {
    ArrayStack<int> s;
    int x = 0;
    check(!s.pop(x), "pop on empty fails");
    check(!s.peek(x), "peek on empty fails");
}

void testClear() {
    ArrayStack<int> s;
    s.push(1);
    s.push(2);
    s.clear();
    check(s.isEmpty(), "clear empties the stack");

    s.push(9);
    int x = 0;
    check(s.pop(x) && x == 9, "stack works after clear");
}

void testCopy() {
    ArrayStack<string> a;
    a.push("Saddar");
    a.push("Blue Area");

    ArrayStack<string> b = a;
    b.push("Faisal Mosque");
    check(a.size() == 2, "original not changed by copy");
    check(b.size() == 3, "copy has the extra item");

    ArrayStack<string> c;
    c = a;
    string s;
    check(c.pop(s) && s == "Blue Area", "assigned copy has the same top");

    ArrayStack<string>& same = c;
    c = same;
    check(c.size() == 1, "self assignment is fine");
}

int main() {
    testOrder();
    testPeek();
    testGrow();
    testEmpty();
    testClear();
    testCopy();

    if (failures == 0) {
        cout << "test_array_stack: all passed" << endl;
        return 0;
    }
    cout << "test_array_stack: " << failures << " failed" << endl;
    return 1;
}
