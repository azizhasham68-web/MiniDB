#pragma once
#include <string>
#include <vector>
#include <iostream>
#include "Record.h"
using namespace std;

class Table {
private:
    string tableName;
    vector<Record> records;

public:
    Table(const string& name) : tableName(name) {}

    string getName() const { return tableName; }

    bool insertRecord(const Record& r) {
        for (const Record& existing : records) {
            if (existing.id == r.id) return false;
        }
        records.push_back(r);
        return true;
    }

    Record* searchById(int id) {
        for (Record& r : records) {
            if (r.id == id) return &r;
        }
        return nullptr;
    }

    void displayAll() const {
        for (const Record& r : records) {
            cout << r.id << " | " << r.name << " | " << r.department << "\n";
        }
    }
};