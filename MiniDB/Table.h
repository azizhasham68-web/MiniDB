#pragma once
#include <string>
#include <iostream>
#include <vector>
#include "BST.h"
using namespace std;

class Table {
private:
    string tableName;
    BST index;
    vector<Record> records;

public:
    Table(string name) : tableName(name) {}

    string getName() const { return tableName; }

    bool insertRecord(Record r) {
        if (index.search(r.id) != nullptr) {
            cout << "Error: Record with ID " << r.id << " already exists.\n";
            return false;
        }
        records.push_back(r);
        index.insert(r);
        return true;
    }

    Record* searchById(int id) {
        return index.search(id);
    }

    bool deleteRecord(int id) {
        if (index.search(id) == nullptr) {
            cout << "Error: Record with ID " << id << " not found.\n";
            return false;
        }
        index.deleteRecord(id);
        for (int i = 0; i < records.size(); i++) {
            if (records[i].id == id) {
                records.erase(records.begin() + i);
                break;
            }
        }
        return true;
    }

    bool updateRecord(int id, string newName, string newDept) {
        Record* r = index.search(id);
        if (r == nullptr) {
            cout << "Error: Record with ID " << id << " not found.\n";
            return false;
        }
        r->name = newName;
        r->department = newDept;

        for (Record& rec : records) {
            if (rec.id == id) {
                rec.name = newName;
                rec.department = newDept;
                break;
            }
        }
        return true;
    }

    void searchByName(string name) {
        bool found = false;
        for (Record& r : records) {
            if (r.name == name) {
                cout << r.id << " | " << r.name << " | " << r.department << "\n";
                found = true;
            }
        }
        if (!found) cout << "No record found with name " << name << "\n";
    }

    void displayAll() {
        if (records.empty()) {
            cout << "Table is empty.\n";
            return;
        }
        cout << "ID | Name | Department\n";
        cout << "------------------------\n";
        index.displayAll();
    }

    vector<Record>& getRecords() { return records; }
};