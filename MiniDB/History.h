#pragma once
#include <string>
#include <iostream>
#include <vector>
using namespace std;

struct HistoryNode {
    string action;
    HistoryNode* next;
    HistoryNode(string a) : action(a), next(nullptr) {}
};

// singly linked list that remembers the last few actions
class History {
private:
    HistoryNode* head;
    HistoryNode* tail;
    int count;
    int maxSize;

    void removeFirst() {
        if (head == nullptr) return;
        HistoryNode* temp = head;
        head = head->next;
        if (head == nullptr) tail = nullptr;
        delete temp;
        count--;
    }

public:
    History(int limit = 20) : head(nullptr), tail(nullptr), count(0), maxSize(limit) {}

    ~History() {
        while (head != nullptr) removeFirst();
    }

    void add(const string& action) {
        HistoryNode* node = new HistoryNode(action);
        if (tail == nullptr) head = tail = node;
        else {
            tail->next = node;
            tail = node;
        }
        count++;
        if (count > maxSize) removeFirst();   // forget the oldest action
    }

    void show() {
        if (head == nullptr) {
            cout << "No actions yet.\n";
            return;
        }
        cout << "Recent actions (oldest first):\n";
        int n = 1;
        for (HistoryNode* cur = head; cur != nullptr; cur = cur->next) {
            cout << " " << n++ << ". " << cur->action << "\n";
        }
    }
    vector<string> getAll() {
        vector<string> out;
        for (HistoryNode* cur = head; cur != nullptr; cur = cur->next)
            out.push_back(cur->action);
        return out;
    }
};