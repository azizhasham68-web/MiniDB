#include <iostream>
#include <string>
#include <vector>
#include <cstdio>
#include "Database.h"
#include "FileHandler.h"
#include "Sorter.h"
#include "History.h"
using namespace std;

History history;

void showTableMenu() {
    cout << "\n===== MiniDB: Tables =====\n";
    cout << "1. Create Table\n";
    cout << "2. List Tables\n";
    cout << "3. Select Table\n";
    cout << "4. Drop Table\n";
    cout << "5. Save All\n";
    cout << "6. Show History\n";
    cout << "0. Exit\n";
    cout << "==========================\n";
    cout << "Enter choice: ";
}

void showRecordMenu(Table* t) {
    cout << "\n===== Table: " << t->getName() << " =====\n";
    cout << "1. Insert Record\n";
    cout << "2. Search by Key\n";
    cout << "3. Search by Another Column\n";
    cout << "4. Update Record\n";
    cout << "5. Delete Record\n";
    cout << "6. Display All (sorted by key)\n";
    cout << "7. Display Sorted by a Column\n";
    cout << "8. Undo Last Delete\n";
    cout << "0. Back to Table Menu\n";
    cout << "==========================\n";
    cout << "Enter choice: ";
}

int readInt(const string& prompt) {
    int x;
    while (true) {
        cout << prompt;
        if (cin >> x) {
            cin.ignore(10000, '\n');
            return x;
        }
        cin.clear();
        cin.ignore(10000, '\n');
        cout << "Please enter a whole number.\n";
    }
}

// reads a table or column name; keeps asking until it is safe
string readName(const string& prompt) {
    const string bad = "\\/:*?\"<>|";
    while (true) {
        string s;
        cout << prompt;
        getline(cin, s);

        size_t start = s.find_first_not_of(" \t");
        if (start == string::npos) {
            cout << "Name cannot be empty.\n";
            continue;
        }
        size_t end = s.find_last_not_of(" \t");
        s = s.substr(start, end - start + 1);

        if (s.find_first_of(" \t") != string::npos) {
            cout << "Spaces are not allowed. Use an underscore instead, like Shopping_Cart.\n";
            continue;
        }
        if (s.find_first_of(bad) != string::npos) {
            cout << "These characters are not allowed: \\ / : * ? \" < > |\n";
            continue;
        }
        return s;
    }
}

vector<string> readValues(Table* t) {
    vector<string> values;
    vector<string>& cols = t->getColumns();
    for (int i = 1; i < cols.size(); i++) {
        string v;
        while (true) {
            cout << "Enter " << cols[i] << ": ";
            getline(cin, v);

            size_t start = v.find_first_not_of(" \t");
            if (start == string::npos) {
                cout << cols[i] << " cannot be empty.\n";
                continue;
            }
            size_t end = v.find_last_not_of(" \t");
            v = v.substr(start, end - start + 1);

            if (v.find('\t') != string::npos) {
                cout << "Tabs are not allowed.\n";
                continue;
            }
            break;
        }
        values.push_back(v);
    }
    return values;
}

int chooseColumn(Table* t, bool allowKey) {
    vector<string>& cols = t->getColumns();
    int start = allowKey ? 0 : 1;
    for (int i = start; i < cols.size(); i++)
        cout << "  " << i << ". " << cols[i] << "\n";
    while (true) {
        int c = readInt("Choose column number: ");
        if (c >= start && c < (int)cols.size()) return c;
        cout << "Invalid column number.\n";
    }
}

void recordMenu(Table* t) {
    int choice;
    do {
        showRecordMenu(t);
        choice = readInt("");

        if (choice == 1) {
            Record r;
            r.id = readInt("Enter " + t->getColumns()[0] + " (whole number): ");
            r.values = readValues(t);
            if (t->insertRecord(r)) {
                cout << "Record inserted successfully.\n";
                history.add("Inserted record " + to_string(r.id) + " into " + t->getName());
            }
        }
        else if (choice == 2) {
            int id = readInt("Enter " + t->getColumns()[0] + " to search: ");
            Record* r = t->searchById(id);
            if (r != nullptr) {
                t->printHeader();
                t->printRecord(*r);
            }
            else cout << "Record not found.\n";
        }
        else if (choice == 3) {
            if (t->getColumns().size() < 2) {
                cout << "This table has only a key column.\n";
            }
            else {
                int col = chooseColumn(t, false);
                string value;
                cout << "Enter value to search: ";
                getline(cin, value);
                t->searchByColumn(col, value);
            }
        }
        else if (choice == 4) {
            int id = readInt("Enter " + t->getColumns()[0] + " to update: ");
            if (t->searchById(id) == nullptr) {
                cout << "Record not found.\n";
            }
            else {
                vector<string> vals = readValues(t);
                if (t->updateRecord(id, vals)) {
                    cout << "Record updated successfully.\n";
                    history.add("Updated record " + to_string(id) + " in " + t->getName());
                }
            }
        }
        else if (choice == 5) {
            int id = readInt("Enter " + t->getColumns()[0] + " to delete: ");
            if (t->deleteRecord(id)) {
                cout << "Record deleted successfully.\n";
                history.add("Deleted record " + to_string(id) + " from " + t->getName());
            }
        }
        else if (choice == 6) {
            t->displayAll();
        }
        else if (choice == 7) {
            if (t->getRecords().empty()) {
                cout << "Table is empty.\n";
            }
            else {
                int col = chooseColumn(t, true);
                vector<Record> sorted = t->getRecords();
                Sorter::sortByColumn(sorted, col);
                t->printHeader();
                for (Record& r : sorted) t->printRecord(r);
            }
        }
        else if (choice == 8) {
            if (t->undoDelete()) {
                cout << "Last deleted record restored.\n";
                history.add("Undid last delete in " + t->getName());
            }
        }
        else if (choice != 0) {
            cout << "Invalid choice. Try again.\n";
        }
    } while (choice != 0);
}

int main() {
    Database db;
    FileHandler::loadAll(db);

    int choice;
    do {
        showTableMenu();
        choice = readInt("");

        if (choice == 1) {
            string name = readName("Enter new table name (no spaces): ");
            if (db.getTable(name) != nullptr) {
                cout << "Error: Table already exists.\n";
            }
            else {
                int n = readInt("How many columns (including the key column)? ");
                if (n < 1) {
                    cout << "A table needs at least one column.\n";
                }
                else {
                    vector<string> cols;
                    for (int i = 0; i < n; i++) {
                        while (true) {
                            string c;
                            if (i == 0)
                                c = readName("Enter name of key column (whole numbers, e.g. id): ");
                            else
                                c = readName("Enter name of column " + to_string(i + 1) + ": ");

                            bool duplicate = false;
                            for (const string& existing : cols)
                                if (existing == c) duplicate = true;

                            if (duplicate) {
                                cout << "That column name is already used.\n";
                                continue;
                            }
                            cols.push_back(c);
                            break;
                        }
                    }
                    if (db.createTable(name, cols)) {
                        cout << "Table created.\n";
                        history.add("Created table " + name);
                        recordMenu(db.getTable(name));
                    }
                }
            }
        }
        else if (choice == 2) {
            db.listTables();
        }
        else if (choice == 3) {
            string name;
            cout << "Enter table name to select: ";
            getline(cin, name);
            Table* t = db.getTable(name);
            if (t != nullptr) recordMenu(t);
            else cout << "Table not found.\n";
        }
        else if (choice == 4) {
            string name;
            cout << "Enter table name to drop: ";
            getline(cin, name);
            if (db.dropTable(name)) {
                remove((name + ".txt").c_str());
                cout << "Table dropped.\n";
                history.add("Dropped table " + name);
            }
        }
        else if (choice == 5) {
            FileHandler::saveAll(db);
        }
        else if (choice == 6) {
            history.show();
        }
        else if (choice != 0) {
            cout << "Invalid choice. Try again.\n";
        }
    } while (choice != 0);

    cout << "Saving data before exit...\n";
    FileHandler::saveAll(db);
    cout << "Goodbye!\n";
    return 0;
}