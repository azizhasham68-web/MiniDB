#pragma once
#include <unordered_map>
#include <string>
#include <vector>
#include <iostream>
#include "Table.h"

using namespace std;

class Database {
private:
    unordered_map<string, Table*> tables;

public:
    ~Database() {
        for (auto& pair : tables) delete pair.second;
    }

    bool createTable(const string& name, const vector<string>& columns) {
        if (tables.find(name) != tables.end()) {
            cout << "Error: Table already exists.\n";
            return false;
        }
        tables[name] = new Table(name, columns);
        return true;
    }

    Table* getTable(const string& name) {
        auto it = tables.find(name);
        if (it == tables.end()) return nullptr;
        return it->second;
    }

    bool dropTable(const string& name) {
        auto it = tables.find(name);
        if (it == tables.end()) {
            cout << "Error: Table not found.\n";
            return false;
        }
        delete it->second;
        tables.erase(it);
        return true;
    }

    void listTables() {
        if (tables.empty()) {
            cout << "No tables exist.\n";
            return;
        }
        cout << "Tables:\n";
        for (auto& pair : tables) {
            cout << " - " << pair.first << " (";
            vector<string>& cols = pair.second->getColumns();
            for (int i = 0; i < cols.size(); i++) {
                cout << cols[i];
                if (i + 1 < cols.size()) cout << ", ";
            }
            cout << ")\n";
        }
    }

    vector<string> getTableNames() {
        vector<string> names;
        for (auto& pair : tables) names.push_back(pair.first);
        return names;
    }
};