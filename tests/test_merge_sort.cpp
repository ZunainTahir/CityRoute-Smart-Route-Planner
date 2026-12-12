#include <iostream>
#include <string>
#include "MergeSort.h"
using namespace std;

int failures = 0;

void check(bool ok, string name) {
    if (!ok) {
        cout << "FAILED: " << name << endl;
        failures++;
    }
}

int nextRandom(long long& seed, int limit) {
    seed = (seed * 1103515245LL + 12345) % 2147483648LL;
    return (int)((seed / 16) % limit);
}

bool isSorted(SortItem* items, int count) {
    for (int i = 1; i < count; i++) {
        if (items[i - 1].key > items[i].key) {
            return false;
        }
    }
    return true;
}

void testEmptyAndSingle() {
    SortItem* none = new SortItem[1];
    mergeSortItems(none, 0);
    check(true, "sorting nothing does not crash");
    delete[] none;

    SortItem one[1];
    one[0].key = 5;
    one[0].id = 7;
    mergeSortItems(one, 1);
    check(one[0].key == 5 && one[0].id == 7, "one item stays the same");
}

void testSmallLists() {
    SortItem items[6];
    double keys[] = {5, 3, 8, 1, 9, 2};
    for (int i = 0; i < 6; i++) {
        items[i].key = keys[i];
        items[i].id = i;
    }
    mergeSortItems(items, 6);
    check(isSorted(items, 6), "six items are sorted");
    check(items[0].key == 1 && items[0].id == 3, "smallest is 1 with id 3");
    check(items[5].key == 9 && items[5].id == 4, "biggest is 9 with id 4");
}

void testAlreadySortedAndReversed() {
    SortItem up[50];
    SortItem down[50];
    for (int i = 0; i < 50; i++) {
        up[i].key = i;
        up[i].id = i;
        down[i].key = 49 - i;
        down[i].id = i;
    }
    mergeSortItems(up, 50);
    mergeSortItems(down, 50);
    check(isSorted(up, 50) && up[0].id == 0 && up[49].id == 49, "sorted list stays sorted");
    check(isSorted(down, 50) && down[0].id == 49 && down[49].id == 0, "reversed list gets turned around");
}

void testEqualKeysKeepTheirOrder() {
    SortItem items[8];
    double keys[] = {2, 1, 2, 1, 2, 1, 2, 1};
    for (int i = 0; i < 8; i++) {
        items[i].key = keys[i];
        items[i].id = i;
    }
    mergeSortItems(items, 8);
    check(items[0].id == 1 && items[1].id == 3 && items[2].id == 5 && items[3].id == 7, "equal ones keep their order, first group");
    check(items[4].id == 0 && items[5].id == 2 && items[6].id == 4 && items[7].id == 6, "equal ones keep their order, second group");
}

void testNegativeAndDecimal() {
    SortItem items[5];
    double keys[] = {0.5, -3.25, 2.75, -0.5, 0};
    for (int i = 0; i < 5; i++) {
        items[i].key = keys[i];
        items[i].id = i;
    }
    mergeSortItems(items, 5);
    check(items[0].key == -3.25 && items[1].key == -0.5 && items[2].key == 0, "negatives come first");
    check(items[3].key == 0.5 && items[4].key == 2.75, "then the positives");
}

void testBigRandomList() {
    int n = 100000;
    SortItem* items = new SortItem[n];
    long long seed = 31337;
    long long idSum = 0;
    for (int i = 0; i < n; i++) {
        items[i].key = nextRandom(seed, 1000000) / 100.0;
        items[i].id = i;
        idSum += i;
    }
    mergeSortItems(items, n);
    check(isSorted(items, n), "100000 random items are sorted");

    long long afterSum = 0;
    for (int i = 0; i < n; i++) {
        afterSum += items[i].id;
    }
    check(afterSum == idSum, "no item was lost or copied");
    delete[] items;
}

int main() {
    testEmptyAndSingle();
    testSmallLists();
    testAlreadySortedAndReversed();
    testEqualKeysKeepTheirOrder();
    testNegativeAndDecimal();
    testBigRandomList();

    if (failures == 0) {
        cout << "test_merge_sort: all passed" << endl;
        return 0;
    }
    cout << "test_merge_sort: " << failures << " failed" << endl;
    return 1;
}
