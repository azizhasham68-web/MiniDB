#pragma once

// our own stack, built from a linked list (last in, first out)
template <typename T>
class LinkedStack {
private:
    struct Node {
        T data;
        Node* next;
        Node(const T& d, Node* n) : data(d), next(n) {}
    };
    Node* topNode;

public:
    LinkedStack() : topNode(nullptr) {}
    ~LinkedStack() { while (!empty()) pop(); }

    LinkedStack(const LinkedStack&) = delete;
    LinkedStack& operator=(const LinkedStack&) = delete;

    void push(const T& value) { topNode = new Node(value, topNode); }

    void pop() {
        if (topNode == nullptr) return;
        Node* temp = topNode;
        topNode = topNode->next;
        delete temp;
    }

    T& top() { return topNode->data; }
    bool empty() const { return topNode == nullptr; }
};