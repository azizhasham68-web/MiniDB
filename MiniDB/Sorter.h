#pragma once
#include <vector>
#include <string>
#include "Record.h"
using namespace std;

class Sorter {
private:
    // true if the whole text is a valid number; the number goes into out
    static bool isNumber(const string& s, double& out) {
        if (s.empty()) return false;
        try {
            size_t pos;
            out = stod(s, &pos);
            return pos == s.size();
        }
        catch (...) {
            return false;
        }
    }

    // returns true if a should come before (or equal to) b
    static bool lessOrEqual(const Record& a, const Record& b, int col) {
        if (col == 0) return a.id <= b.id;
        const string& x = a.values[col - 1];
        const string& y = b.values[col - 1];
        double dx, dy;
        if (isNumber(x, dx) && isNumber(y, dy)) return dx <= dy;
        return x <= y;
    }

    static void merge(vector<Record>& arr, int left, int mid, int right, int col) {
        vector<Record> leftArr(arr.begin() + left, arr.begin() + mid + 1);
        vector<Record> rightArr(arr.begin() + mid + 1, arr.begin() + right + 1);

        int i = 0, j = 0, k = left;
        while (i < leftArr.size() && j < rightArr.size()) {
            if (lessOrEqual(leftArr[i], rightArr[j], col))
                arr[k++] = leftArr[i++];
            else
                arr[k++] = rightArr[j++];
        }
        while (i < leftArr.size()) arr[k++] = leftArr[i++];
        while (j < rightArr.size()) arr[k++] = rightArr[j++];
    }

    static void mergeSort(vector<Record>& arr, int left, int right, int col) {
        if (left < right) {
            int mid = (left + right) / 2;
            mergeSort(arr, left, mid, col);
            mergeSort(arr, mid + 1, right, col);
            merge(arr, left, mid, right, col);
        }
    }

public:
    // col 0 = key column, col 1 and above = the other columns
    static void sortByColumn(vector<Record>& records, int col) {
        if (records.empty()) return;
        mergeSort(records, 0, (int)records.size() - 1, col);
    }
};