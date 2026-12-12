#pragma once
#include <vector>
#include <algorithm>
#include "Record.h"
using namespace std;

struct BSTNode {
    Record data;
    BSTNode* left;
    BSTNode* right;
    int height;   // height of the subtree rooted at this node
    BSTNode(Record r) : data(r), left(nullptr), right(nullptr), height(1) {}
};

// AVL tree: a binary search tree that rebalances itself
class BST {
private:
    BSTNode* root;

    int getHeight(BSTNode* n) { return n == nullptr ? 0 : n->height; }

    void updateHeight(BSTNode* n) {
        n->height = 1 + max(getHeight(n->left), getHeight(n->right));
    }

    // positive = left side is heavier, negative = right side is heavier
    int balanceFactor(BSTNode* n) {
        return n == nullptr ? 0 : getHeight(n->left) - getHeight(n->right);
    }

    BSTNode* rotateRight(BSTNode* y) {
        BSTNode* x = y->left;
        y->left = x->right;
        x->right = y;
        updateHeight(y);
        updateHeight(x);
        return x;
    }

    BSTNode* rotateLeft(BSTNode* x) {
        BSTNode* y = x->right;
        x->right = y->left;
        y->left = x;
        updateHeight(x);
        updateHeight(y);
        return y;
    }

    // fixes the node if it became unbalanced, and returns the new subtree root
    BSTNode* rebalance(BSTNode* node) {
        updateHeight(node);
        int bf = balanceFactor(node);

        if (bf > 1) {                                   // left heavy
            if (balanceFactor(node->left) < 0)          // left-right case
                node->left = rotateLeft(node->left);
            return rotateRight(node);                   // left-left case
        }
        if (bf < -1) {                                  // right heavy
            if (balanceFactor(node->right) > 0)         // right-left case
                node->right = rotateRight(node->right);
            return rotateLeft(node);                    // right-right case
        }
        return node;
    }

    BSTNode* insert(BSTNode* node, Record r) {
        if (node == nullptr) return new BSTNode(r);
        if (r.id < node->data.id) node->left = insert(node->left, r);
        else if (r.id > node->data.id) node->right = insert(node->right, r);
        else return node;   // duplicate keys are not added
        return rebalance(node);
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
            if (node->left == nullptr || node->right == nullptr) {
                BSTNode* child = (node->left != nullptr) ? node->left : node->right;
                delete node;
                return child;   // may be nullptr; that is fine
            }
            BSTNode* successor = findMin(node->right);
            node->data = successor->data;
            node->right = deleteNode(node->right, successor->data.id);
        }
        return rebalance(node);
    }

    void inorder(BSTNode* node, vector<Record>& out) {
        if (node == nullptr) return;
        inorder(node->left, out);
        out.push_back(node->data);
        inorder(node->right, out);
    }

    void destroy(BSTNode* node) {
        if (node == nullptr) return;
        destroy(node->left);
        destroy(node->right);
        delete node;
    }

public:
    BST() : root(nullptr) {}
    ~BST() { destroy(root); }

    void insert(Record r) { root = insert(root, r); }

    Record* search(int id) {
        BSTNode* result = search(root, id);
        if (result != nullptr) return &result->data;
        return nullptr;
    }

    void deleteRecord(int id) { root = deleteNode(root, id); }

    // returns all records sorted by key (inorder traversal)
    void getAllSorted(vector<Record>& out) { inorder(root, out); }

    // height of the whole tree, useful for showing balance in the viva
    int treeHeight() { return getHeight(root); }
};