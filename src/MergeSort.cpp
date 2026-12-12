#include "MergeSort.h"

void mergeParts(SortItem* items, SortItem* temp, int left, int middle, int right) {
    int i = left;
    int j = middle;
    int k = left;
    while (i < middle && j < right) {
        if (items[i].key <= items[j].key) {
            temp[k] = items[i];
            i++;
        } else {
            temp[k] = items[j];
            j++;
        }
        k++;
    }
    while (i < middle) {
        temp[k] = items[i];
        i++;
        k++;
    }
    while (j < right) {
        temp[k] = items[j];
        j++;
        k++;
    }
    for (int x = left; x < right; x++) {
        items[x] = temp[x];
    }
}

void mergeSortRange(SortItem* items, SortItem* temp, int left, int right) {
    if (right - left < 2) {
        return;
    }
    int middle = (left + right) / 2;
    mergeSortRange(items, temp, left, middle);
    mergeSortRange(items, temp, middle, right);
    mergeParts(items, temp, left, middle, right);
}

void mergeSortItems(SortItem* items, int count) {
    if (count < 2) {
        return;
    }
    SortItem* temp = new SortItem[count];
    mergeSortRange(items, temp, 0, count);
    delete[] temp;
}
