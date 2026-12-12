#pragma once
#include <fstream>
#include <string>
#include <vector>
#include <iostream>
#include "Table.h"
#include "Database.h"
using namespace std;

class FileHandler {
private:
    static vector<string> split(const string& line, char sep) {
        vector<string> parts;
        string current;
        for (char c : line) {
            if (c == sep) {
                parts.push_back(current);
                current = "";
            }
            else current += c;
        }
        parts.push_back(current);
        return parts;
    }

    static string join(const vector<string>& parts, char sep) {
        string result;
        for (int i = 0; i < parts.size(); i++) {
            result += parts[i];
            if (i + 1 < parts.size()) result += sep;
        }
        return result;
    }

public:
    static void saveTable(Table& table) {
        ofstream file(table.getName() + ".txt");
        if (!file.is_open()) {
            cout << "Error: Could not save table " << table.getName() << ".\n";
            return;
        }
        file << join(table.getColumns(), '\t') << "\n";
        for (Record& r : table.getRecords()) {
            file << r.id;
            for (const string& v : r.values) file << '\t' << v;
            file << "\n";
        }
        file.close();
    }

    static void loadTable(Database& db, const string& name) {
        ifstream file(name + ".txt");
        if (!file.is_open()) return;

        string header;
        if (!getline(file, header)) return;
        vector<string> columns = split(header, '\t');

        if (!db.createTable(name, columns)) return;
        Table* table = db.getTable(name);

        string line;
        while (getline(file, line)) {
            if (line.empty()) continue;
            vector<string> parts = split(line, '\t');
            if (parts.size() != columns.size()) continue;
            try {
                Record r;
                r.id = stoi(parts[0]);
                for (int i = 1; i < parts.size(); i++) r.values.push_back(parts[i]);
                table->insertRecord(r);
            }
            catch (...) {
            }
        }
        file.close();
    }

    static void saveAll(Database& db) {
        ofstream list("tables.txt");
        if (!list.is_open()) {
            cout << "Error: Could not save table list.\n";
            return;
        }
        for (const string& name : db.getTableNames()) {
            list << name << "\n";
            saveTable(*db.getTable(name));
        }
        list.close();
        cout << "All tables saved.\n";
    }

    static void loadAll(Database& db) {
        ifstream list("tables.txt");
        if (!list.is_open()) return;
        string name;
        while (getline(list, name)) {
            if (name.empty()) continue;
            loadTable(db, name);
        }
        list.close();
    }
};