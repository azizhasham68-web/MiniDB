#pragma once
#include <fstream>
#include <string>
#include "Table.h"
using namespace std;

class FileHandler {
public:
    static void saveTable(Table& table) {
        ofstream file(table.getName() + ".txt");
        if (!file.is_open()) {
            cout << "Error: Could not save table.\n";
            return;
        }
        for (Record& r : table.getRecords()) {
            file << r.id << "," << r.name << "," << r.department << "\n";
        }
        file.close();
        cout << "Table saved successfully.\n";
    }

    static void loadTable(Table& table) {
        ifstream file(table.getName() + ".txt");
        if (!file.is_open()) {
            return;
        }
        string line;
        while (getline(file, line)) {
            Record r;
            int comma1 = line.find(',');
            int comma2 = line.find(',', comma1 + 1);
            r.id = stoi(line.substr(0, comma1));
            r.name = line.substr(comma1 + 1, comma2 - comma1 - 1);
            r.department = line.substr(comma2 + 1);
            table.insertRecord(r);
        }
        file.close();
    }
};