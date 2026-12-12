#pragma once
#include <string>
#include <vector>
using namespace std;

struct Record {
    int id = 0;              // the first column, always a whole number (the key)
    vector<string> values;   // all the other columns, in order
};