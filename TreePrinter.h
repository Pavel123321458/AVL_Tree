#pragma once
#include <iostream>
#include <string>

namespace my_labs {

template <typename T>
class Avl_tree;

template <typename T>
struct TreePrinter {
private:
    using Node = typename Avl_tree<T>::Node;
    static void printNode(
        const Node* node,
        std::ostream& out,
        std::string prefix,
        bool last)
    {
        if (node == nullptr) {
            return;
        }

        out << prefix;

        if (last == true) {
            out << "└── ";
        } else {
            out << "├── ";
        }

        out << node->value << '\n';

        const Node* left = node->left.get();
        const Node* right = node->right.get();

        if (last == true) {
            prefix += "    ";
        } else {
            prefix += "│   ";
        }

        if (left != nullptr) {
            if (right == nullptr) {
                printNode(left, out, prefix, true);
            } else {
                printNode(left, out, prefix, false);
            }
        }

        if (right != nullptr) {
            printNode(right, out, prefix, true);
        }
    }
public:
    static void print(
        const Avl_tree<T>& tree,
        std::ostream& out = std::cout)
    {
        const Node* root = tree.root.get();

        if (root == nullptr) {
            out << "(empty tree)\n";
            return;
        }

        out << root->value << '\n';

        const Node* left = root->left.get();
        const Node* right = root->right.get();

        if (left != nullptr) {
            if (right == nullptr) {
                printNode(left, out, "", true);
            } else {
                printNode(left, out, "", false);
            }
        }

        if (right != nullptr) {
            printNode(right, out, "", true);
        }
    }
};

}
