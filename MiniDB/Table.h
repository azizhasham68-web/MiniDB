#pragma once
#include <string>
#include <iostream>
#include <vector>
#include "BST.h"
#include "Stack.h"
using namespace std;

class Table {
private:
    string tableName;
    vector<string> columns;                // columns[0] is the key column
    BST index;                             // AVL tree, indexes records by key
    vector<Record> records;                // flat list, used for saving, sorting and scanning
    LinkedStack<Record> deletedStack;      // our own stack, remembers deleted records for undo

public:
    Table(string name, vector<string> cols) : tableName(name), columns(cols) {}

    string getName() const { return tableName; }
    vector<string>& getColumns() { return columns; }
    vector<Record>& getRecords() { return records; }

    // returns the column number for a name, or -1 if not found
    int findColumn(const string& colName) {
        for (int i = 0; i < columns.size(); i++) {
            if (columns[i] == colName) return i;
        }
        return -1;
    }

    void printHeader() {
        for (int i = 0; i < columns.size(); i++) {
            cout << columns[i];
            if (i + 1 < columns.size()) cout << " | ";
        }
        cout << "\n";
        cout << "------------------------\n";
    }

    void printRecord(const Record& r) {
        cout << r.id;
        for (const string& v : r.values) cout << " | " << v;
        cout << "\n";
    }

    bool insertRecord(Record r) {
        if (r.values.size() + 1 != columns.size()) {
            cout << "Error: Wrong number of values.\n";
            return false;
        }
        if (index.search(r.id) != nullptr) {
            cout << "Error: Record with " << columns[0] << " " << r.id << " already exists.\n";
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
        Record* found = index.search(id);
        if (found == nullptr) {
            cout << "Error: Record not found.\n";
            return false;
        }
        deletedStack.push(*found);   // save a copy before deleting
        index.deleteRecord(id);
        for (int i = 0; i < records.size(); i++) {
            if (records[i].id == id) {
                records.erase(records.begin() + i);
                break;
            }
        }
        return true;
    }

    bool undoDelete() {
        if (deletedStack.empty()) {
            cout << "Nothing to undo.\n";
            return false;
        }
        Record r = deletedStack.top();
        deletedStack.pop();
        return insertRecord(r);
    }

    // newValues holds every column except the key
    bool updateRecord(int id, vector<string> newValues) {
        Record* r = index.search(id);
        if (r == nullptr) {
            cout << "Error: Record not found.\n";
            return false;
        }
        if (newValues.size() + 1 != columns.size()) {
            cout << "Error: Wrong number of values.\n";
            return false;
        }
        r->values = newValues;
        for (Record& rec : records) {
            if (rec.id == id) {
                rec.values = newValues;
                break;
            }
        }
        return true;
    }

    // linear search on any non-key column (colIndex 1 and above)
    void searchByColumn(int colIndex, const string& value) {
        bool found = false;
        for (Record& r : records) {
            if (r.values[colIndex - 1] == value) {
                if (!found) printHeader();
                printRecord(r);
                found = true;
            }
        }
        if (!found) cout << "No record found with " << columns[colIndex] << " = " << value << "\n";
    }

    void displayAll() {
        if (records.empty()) {
            cout << "Table is empty.\n";
            return;
        }
        vector<Record> sorted;
        index.getAllSorted(sorted);
        printHeader();
        for (Record& r : sorted) printRecord(r);
    }
};