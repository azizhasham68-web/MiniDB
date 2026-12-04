#pragma once
#include "Record.h"
#include <iostream>
using namespace std;

struct BSTNode {
    Record data;
    BSTNode* left;
    BSTNode* right;
    BSTNode(Record r) : data(r), left(nullptr), right(nullptr) {}
};

class BST {
private:
    BSTNode* root;

    BSTNode* insert(BSTNode* node, Record r) {
        if (node == nullptr) return new BSTNode(r);
        if (r.id < node->data.id) node->left = insert(node->left, r);
        else if (r.id > node->data.id) node->right = insert(node->right, r);
        return node;
    }

    BSTNode* search(BSTNode* node, int id) {
        if (node == nullptr || node->data.id == id) return node;
        if (id < node->data.id) return search(node->left, id);
        return search(node->right, id);
    }

    BSTNode* findMin(BSTNode* node) {
        while (node->left != nullptr) node = node->left;
        return node;
    }

    BSTNode* deleteNode(BSTNode* node, int id) {
        if (node == nullptr) return nullptr;
        if (id < node->data.id) node->left = deleteNode(node->left, id);
        else if (id > node->data.id) node->right = deleteNode(node->right, id);
        else {
            if (node->left == nullptr) {
                BSTNode* temp = node->right;
                delete node;
                return temp;
            }
            else if (node->right == nullptr) {
                BSTNode* temp = node->left;
                delete node;
                return temp;
            }
            BSTNode* temp = findMin(node->right);
            node->data = temp->data;
            node->right = deleteNode(node->right, temp->data.id);
        }
        return node;
    }

    void inorder(BSTNode* node) {
        if (node == nullptr) return;
        inorder(node->left);
        cout << node->data.id << " | " << node->data.name << " | " << node->data.department << "\n";
        inorder(node->right);
    }

public:
    BST() : root(nullptr) {}

    void insert(Record r) { root = insert(root, r); }

    Record* search(int id) {
        BSTNode* result = search(root, id);
        if (result != nullptr) return &result->data;
        return nullptr;
    }

    void deleteRecord(int id) { root = deleteNode(root, id); }

    void displayAll() { inorder(root); }
};