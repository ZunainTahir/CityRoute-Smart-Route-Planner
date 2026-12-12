#pragma once

struct SortItem {
    double key;
    int id;

    SortItem() {
        key = 0;
        id = -1;
    }
};

void mergeSortItems(SortItem* items, int count);
