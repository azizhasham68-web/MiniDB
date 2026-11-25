#include <iostream>
#include "Table.h"
using namespace std;

int main() {
    Table students("Students");

    students.insertRecord({ 1, "Ali", "CS" });
    students.insertRecord({ 2, "Sara", "EE" });
    students.insertRecord({ 3, "Usman", "ME" });

    cout << "All records:\n";
    students.displayAll();

    Record* found = students.searchById(2);
    if (found != nullptr) {
        cout << "Found: " << found->name << "\n";
    }
    else {
        cout << "Not found\n";
    }

    return 0;
}