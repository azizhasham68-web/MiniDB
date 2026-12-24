# MiniDB

MiniDB is a small database I built in C++ for my Data Structures and Algorithms semester project at GIKI (CS-214). You can make your own tables with whatever columns you want, like a Students table or a ShoppingCart table, and then add, search, edit, delete and sort records. Everything is saved to text files and loaded back when the program starts.

## How it works

The first column of every table is a whole number that acts as the key. Records are stored in an AVL tree sorted by that key, so finding a record by its key is fast. The same records are also kept in a vector, which makes saving, sorting and searching other columns easy. Tables are looked up by name using a hash map.

Sorting uses a merge sort that I wrote myself. Undo for deleted records uses a stack I built from a linked list, and the list of recent actions is a linked list too. The vector and the hash map come from the C++ standard library, and the graphical interface uses the Dear ImGui library. The data structures underneath are my own code.

## What you can do

Create, list, select and drop tables. Insert , update and delete records. Search by key, and search or filter by any other column. Sort by any column, where numbers are sorted as numbers. Undo the last deleted record, and see a history of your last 20 actions. There is a graphical version and a console version, and both use the same engine.

## Files

GuiMain.cpp is the graphical interface and MiniDB.cpp is the console interface. The engine is in Record.h, BST.h, Table.h, Database.h, Sorter.h, FileHandler.h, History.h and Stack.h. The imgui folder holds the Dear ImGui library.

## Running it

Open MiniDB.slnx in Visual Studio, make sure the Desktop development with C++ workload is installed, and press Ctrl+F5. Close the window normally so your data gets saved. To run the console version instead, exclude GuiMain.cpp from the build in its Properties and include MiniDB.cpp.

## Author

Muhammad Hasham Aziz
registration number 2025529
