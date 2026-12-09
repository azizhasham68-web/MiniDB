#pragma once
#include <vector>
#include "Record.h"
using namespace std;

class Sorter {
private:
    static void merge(vector<Record>& arr, int left, int mid, int right) {
        vector<Record> leftArr(arr.begin() + left, arr.begin() + mid + 1);
        vector<Record> rightArr(arr.begin() + mid + 1, arr.begin() + right + 1);

        int i = 0, j = 0, k = left;
        while (i < leftArr.size() && j < rightArr.size()) {
            if (leftArr[i].name <= rightArr[j].name)
                arr[k++] = leftArr[i++];
            else
                arr[k++] = rightArr[j++];
        }
        while (i < leftArr.size()) arr[k++] = leftArr[i++];
        while (j < rightArr.size()) arr[k++] = rightArr[j++];
    }

    static void mergeSort(vector<Record>& arr, int left, int right) {
        if (left < right) {
            int mid = (left + right) / 2;
            mergeSort(arr, left, mid);
            mergeSort(arr, mid + 1, right);
            merge(arr, left, mid, right);
        }
    }

public:
    static void sortByName(vector<Record>& records) {
        if (records.empty()) return;
        mergeSort(records, 0, records.size() - 1);
    }
};