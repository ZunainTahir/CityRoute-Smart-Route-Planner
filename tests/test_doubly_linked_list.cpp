#include <iostream>
#include <string>
#include "DoublyLinkedList.h"
using namespace std;

int failures = 0;

void check(bool ok, string name) {
    if (!ok) {
        cout << "FAILED: " << name << endl;
        failures++;
    }
}

bool isSame(DoublyLinkedList<int>& list, int expected[], int n) {
    if (list.size() != n) {
        return false;
    }
    DoublyLinkedList<int>::ListNode* p = list.getHead();
    for (int i = 0; i < n; i++) {
        if (p == nullptr || p->data != expected[i]) {
            return false;
        }
        p = p->next;
    }
    if (p != nullptr) {
        return false;
    }
    p = list.getTail();
    for (int i = n - 1; i >= 0; i--) {
        if (p == nullptr || p->data != expected[i]) {
            return false;
        }
        p = p->prev;
    }
    return p == nullptr;
}

string joinForward(DoublyLinkedList<string>& list) {
    string result = "";
    DoublyLinkedList<string>::ListNode* p = list.getHead();
    while (p != nullptr) {
        if (result != "") {
            result = result + ",";
        }
        result = result + p->data;
        p = p->next;
    }
    return result;
}

string joinBackward(DoublyLinkedList<string>& list) {
    string result = "";
    DoublyLinkedList<string>::ListNode* p = list.getTail();
    while (p != nullptr) {
        if (result != "") {
            result = result + ",";
        }
        result = result + p->data;
        p = p->prev;
    }
    return result;
}

void testPushFrontBack() {
    DoublyLinkedList<int> list;
    check(list.isEmpty(), "new list is empty");

    list.pushBack(1);
    list.pushBack(2);
    list.pushBack(3);
    list.pushFront(0);

    int expected[] = {0, 1, 2, 3};
    check(isSame(list, expected, 4), "order forward and backward");
    check(*list.front() == 0, "front is 0");
    check(*list.back() == 3, "back is 3");
}

void testPopFrontBack() {
    DoublyLinkedList<int> list;
    list.pushBack(1);
    list.pushBack(2);
    list.pushBack(3);

    int x = 0;
    check(list.popBack(x) && x == 3, "popBack gives 3");
    check(list.popFront(x) && x == 1, "popFront gives 1");
    int one[] = {2};
    check(isSame(list, one, 1), "one item left");
    check(list.popBack(x) && x == 2, "popBack gives the last item");
    check(list.isEmpty(), "empty now");
    check(!list.popFront(x), "popFront on empty fails");
    check(!list.popBack(x), "popBack on empty fails");

    list.pushFront(7);
    list.pushBack(8);
    int again[] = {7, 8};
    check(isSame(list, again, 2), "list works after being emptied");
}

void testInsertAt() {
    DoublyLinkedList<int> list;
    check(list.insertAt(0, 2), "insert into empty list");
    check(list.insertAt(0, 1), "insert at front");
    check(list.insertAt(2, 4), "insert at back");
    check(list.insertAt(2, 3), "insert in the middle");

    int expected[] = {1, 2, 3, 4};
    check(isSame(list, expected, 4), "order after inserts");

    check(!list.insertAt(10, 99), "bad index rejected");
    check(!list.insertAt(-1, 99), "negative index rejected");
    check(list.size() == 4, "size did not change");
}

void testRemoveAt() {
    DoublyLinkedList<int> list;
    for (int i = 1; i <= 5; i++) {
        list.pushBack(i);
    }

    list.removeAt(2);
    int a[] = {1, 2, 4, 5};
    check(isSame(list, a, 4), "remove middle");

    list.removeAt(0);
    int b[] = {2, 4, 5};
    check(isSame(list, b, 3), "remove head");

    list.removeAt(2);
    int c[] = {2, 4};
    check(isSame(list, c, 2), "remove tail");

    list.pushBack(6);
    int d[] = {2, 4, 6};
    check(isSame(list, d, 3), "pushBack after removing the tail");

    check(!list.removeAt(3), "bad index rejected");
    check(!list.removeAt(-1), "negative index rejected");

    DoublyLinkedList<int> single;
    single.pushBack(1);
    check(single.removeAt(0), "remove the only item");
    check(single.isEmpty() && single.front() == nullptr && single.back() == nullptr, "nothing left");
}

void testAt() {
    DoublyLinkedList<int> list;
    for (int i = 0; i < 10; i++) {
        list.pushBack(i);
    }

    bool allRight = true;
    for (int i = 0; i < 10; i++) {
        if (list.at(i) == nullptr || *list.at(i) != i) {
            allRight = false;
        }
    }
    check(allRight, "at works from both ends");

    *list.at(9) = 90;
    check(*list.back() == 90, "changing through at works");
    check(list.at(10) == nullptr, "at out of range");
    check(list.at(-1) == nullptr, "at negative");

    DoublyLinkedList<int> empty;
    check(empty.front() == nullptr && empty.back() == nullptr, "front and back of empty");
}

void testMoveItem() {
    DoublyLinkedList<int> list;
    for (int i = 0; i < 6; i++) {
        list.pushBack(i);
    }

    check(list.moveItem(0, 3), "move 0 to 3");
    int a[] = {1, 2, 3, 0, 4, 5};
    check(isSame(list, a, 6), "after moving forward");

    check(list.moveItem(4, 1), "move 4 to 1");
    int b[] = {1, 4, 2, 3, 0, 5};
    check(isSame(list, b, 6), "after moving backward");

    check(list.moveItem(2, 2), "move to the same place");
    check(isSame(list, b, 6), "nothing changed");

    check(list.moveItem(0, 5), "move first to last");
    int c[] = {4, 2, 3, 0, 5, 1};
    check(isSame(list, c, 6), "after moving to the end");

    check(list.moveItem(5, 0), "move last to first");
    check(isSame(list, b, 6), "after moving to the front");

    check(!list.moveItem(6, 0), "bad from index");
    check(!list.moveItem(0, 6), "bad to index");
    check(!list.moveItem(-1, 2), "negative index");
    check(isSame(list, b, 6), "bad moves change nothing");
}

void testReverse() {
    DoublyLinkedList<int> empty;
    empty.reverse();
    check(empty.isEmpty(), "reverse empty");

    DoublyLinkedList<int> one;
    one.pushBack(1);
    one.reverse();
    int single[] = {1};
    check(isSame(one, single, 1), "reverse one item");

    DoublyLinkedList<int> list;
    for (int i = 1; i <= 4; i++) {
        list.pushBack(i);
    }
    list.reverse();
    int a[] = {4, 3, 2, 1};
    check(isSame(list, a, 4), "reversed order");

    list.pushBack(0);
    list.pushFront(9);
    int b[] = {9, 4, 3, 2, 1, 0};
    check(isSame(list, b, 6), "pushes after reverse");
}

void testContainsClear() {
    DoublyLinkedList<string> list;
    list.pushBack("Saddar");
    list.pushBack("Blue Area");
    check(list.contains("Saddar"), "contains Saddar");
    check(!list.contains("Murree Road"), "does not contain Murree Road");

    list.clear();
    check(list.isEmpty(), "clear empties it");
    check(!list.contains("Saddar"), "nothing after clear");
    list.pushBack("New");
    check(joinForward(list) == "New", "works after clear");
}

void testCopy() {
    DoublyLinkedList<int> a;
    a.pushBack(1);
    a.pushBack(2);

    DoublyLinkedList<int> b = a;
    b.pushBack(3);
    int ea[] = {1, 2};
    int eb[] = {1, 2, 3};
    check(isSame(a, ea, 2), "original not changed");
    check(isSame(b, eb, 3), "copy has the extra item");

    DoublyLinkedList<int> c;
    c.pushBack(99);
    c = a;
    check(isSame(c, ea, 2), "assignment copies");

    DoublyLinkedList<int>& same = c;
    c = same;
    check(isSame(c, ea, 2), "self assignment is fine");
}

void testTripStops() {
    DoublyLinkedList<string> stops;
    stops.pushBack("Saddar");
    stops.pushBack("Blue Area");
    stops.pushBack("Faisal Mosque");
    stops.pushBack("F-6 Markaz");
    check(joinForward(stops) == "Saddar,Blue Area,Faisal Mosque,F-6 Markaz", "stops in the order added");
    check(joinBackward(stops) == "F-6 Markaz,Faisal Mosque,Blue Area,Saddar", "stops walked backwards");

    stops.moveItem(3, 1);
    check(joinForward(stops) == "Saddar,F-6 Markaz,Blue Area,Faisal Mosque", "F-6 moved to second");

    stops.removeAt(2);
    check(joinForward(stops) == "Saddar,F-6 Markaz,Faisal Mosque", "Blue Area removed");

    stops.insertAt(1, "Centaurus");
    check(joinForward(stops) == "Saddar,Centaurus,F-6 Markaz,Faisal Mosque", "Centaurus added");
    check(joinBackward(stops) == "Faisal Mosque,F-6 Markaz,Centaurus,Saddar", "backwards after all the changes");
}

void testBigList() {
    DoublyLinkedList<int> list;
    int n = 200000;
    for (int i = 0; i < n; i++) {
        list.pushBack(i);
    }
    check(list.size() == n, "big list size");
    check(*list.at(n - 1) == n - 1 && *list.at(n / 2) == n / 2, "at in a big list");

    long long forward = 0;
    DoublyLinkedList<int>::ListNode* p = list.getHead();
    while (p != nullptr) {
        forward += p->data;
        p = p->next;
    }
    long long backward = 0;
    p = list.getTail();
    while (p != nullptr) {
        backward += p->data;
        p = p->prev;
    }
    long long expected = (long long)n * (n - 1) / 2;
    check(forward == expected && backward == expected, "sums forward and backward");
}

int main() {
    testPushFrontBack();
    testPopFrontBack();
    testInsertAt();
    testRemoveAt();
    testAt();
    testMoveItem();
    testReverse();
    testContainsClear();
    testCopy();
    testTripStops();
    testBigList();

    if (failures == 0) {
        cout << "test_doubly_linked_list: all passed" << endl;
        return 0;
    }
    cout << "test_doubly_linked_list: " << failures << " failed" << endl;
    return 1;
}
