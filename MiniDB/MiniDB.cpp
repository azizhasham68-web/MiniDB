#include <iostream>
#include <string>
#include "Table.h"
using namespace std;

void showMenu() {
    cout << "\n===== MiniDB =====\n";
    cout << "1. Insert Record\n";
    cout << "2. Search by ID\n";
    cout << "3. Search by Name\n";
    cout << "4. Update Record\n";
    cout << "5. Delete Record\n";
    cout << "6. Display All Records\n";
    cout << "0. Exit\n";
    cout << "==================\n";
    cout << "Enter choice: ";
}

int main() {
    Table students("Students");
    int choice;

    do {
        showMenu();
        cin >> choice;
        cin.ignore();

        if (choice == 1) {
            Record r;
            cout << "Enter ID: ";
            cin >> r.id;
            cin.ignore();
            cout << "Enter Name: ";
            getline(cin, r.name);
            cout << "Enter Department: ";
            getline(cin, r.department);
            if (students.insertRecord(r))
                cout << "Record inserted successfully.\n";
        }
        else if (choice == 2) {
            int id;
            cout << "Enter ID to search: ";
            cin >> id;
            Record* r = students.searchById(id);
            if (r != nullptr)
                cout << "Found: " << r->id << " | " << r->name << " | " << r->department << "\n";
            else
                cout << "Record not found.\n";
        }
        else if (choice == 3) {
            string name;
            cout << "Enter Name to search: ";
            cin.ignore();
            getline(cin, name);
            students.searchByName(name);
        }
        else if (choice == 4) {
            int id;
            string newName, newDept;
            cout << "Enter ID to update: ";
            cin >> id;
            cin.ignore();
            cout << "Enter new Name: ";
            getline(cin, newName);
            cout << "Enter new Department: ";
            getline(cin, newDept);
            if (students.updateRecord(id, newName, newDept))
                cout << "Record updated successfully.\n";
        }
        else if (choice == 5) {
            int id;
            cout << "Enter ID to delete: ";
            cin >> id;
            if (students.deleteRecord(id))
                cout << "Record deleted successfully.\n";
        }
        else if (choice == 6) {
            students.displayAll();
        }
        else if (choice != 0) {
            cout << "Invalid choice. Try again.\n";
        }

    } while (choice != 0);

    cout << "Goodbye!\n";
    return 0;
}