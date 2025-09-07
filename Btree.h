#pragma once

#include <iostream>
#include <fstream>
#include <map>
#include <vector>
#include <queue>
#include <algorithm>
#include <cmath> // For std::ceil
#include <optional> // Necesario para el valor de retorno opcional
#include <utility>  // Necesario para std::pair

// Forward declaration for Node
template <typename T> struct Node;

template <typename T>
struct Node {
    bool is_leaf;
    std::size_t degree; // maximum number of children (order of the tree)
    std::size_t size;   // current number of items (keys)
    T* item;            // Array to store keys
    Node<T>** children; // Array to store child pointers (internal nodes)
                        // For leaf nodes, children[degree-1] will store the 'next' leaf pointer.
    Node<T>* parent;    // Pointer to the parent node
    std::pair<int, int>* data_pointers;

public:
    Node(std::size_t _degree) { // Constructor
        this->is_leaf = false;
        this->degree = _degree;
        this->size = 0;
        this->item = new T[degree - 1]();
        this->children = new Node<T>*[degree]();
        this->parent = nullptr;
        this->data_pointers = new std::pair<int, int>[degree - 1]();
    }

    ~Node() { // Destructor
        delete[] item;
        delete[] children;
        delete[] data_pointers;
    }
};

template <typename T>
class BPlusTree {
    Node<T>* root;
    std::size_t degree;

private:
    void updateParentRecursive(Node<T>* node, T old_key, T new_key) {
        if (node == nullptr || node->parent == nullptr) {
            return;
        }
        Node<T>* parent = node->parent;
        for (int i = 0; i < parent->size; ++i) {
            if (parent->item[i] == old_key) {
                parent->item[i] = new_key;
                return;
            }
        }
        updateParentRecursive(parent, old_key, new_key);
    }

public:
    BPlusTree(std::size_t _degree) { // Constructor
        if (_degree < 3) { // Degree must be at least 3 for internal node rebalancing
            std::cerr << "Warning: Degree must be at least 3. Setting degree to 3." << std::endl;
            this->degree = 3;
        } else {
            this->degree = _degree;
        }
        this->root = nullptr;
    }

    ~BPlusTree() {
        clear(this->root);
    }

    Node<T>* getroot() {
        return this->root;
    }

    // ... (Las funciones BPlusTreeSearch, BPlusTreeRangeSearch, range_search, search, find_index, item_insert, etc., permanecen sin cambios)
    Node<T>* BPlusTreeSearch(Node<T>* node, T key) {
        if (node == nullptr) {
            return nullptr;
        } else {
            Node<T>* cursor = node;
            while (!cursor->is_leaf) {
                int i = 0;
                for (i = 0; i < cursor->size; i++) {
                    if (key < cursor->item[i]) {
                        cursor = cursor->children[i];
                        break;
                    }
                }
                if (i == cursor->size) {
                    cursor = cursor->children[i];
                }
            }
            for (int i = 0; i < cursor->size; i++) {
                if (cursor->item[i] == key) {
                    return cursor;
                }
            }
            return nullptr;
        }
    }

    Node<T>* BPlusTreeRangeSearch(Node<T>* node, T key) {
        if (node == nullptr) {
            return nullptr;
        } else {
            Node<T>* cursor = node;
            while (!cursor->is_leaf) {
                int i = 0;
                for (i = 0; i < cursor->size; i++) {
                    if (key < cursor->item[i]) {
                        cursor = cursor->children[i];
                        break;
                    }
                }
                if (i == cursor->size) {
                    cursor = cursor->children[i];
                }
            }
            return cursor;
        }
    }

    std::vector<std::pair<int, int>> range_search(T start, T end) {
        std::vector<std::pair<int, int>> result_pointers;
        Node<T>* start_node = BPlusTreeRangeSearch(this->root, start);
        
        if (start_node == nullptr) {
            return result_pointers;
        }

        Node<T>* cursor = start_node;
        while (cursor != nullptr) {
            for (int i = 0; i < cursor->size; i++) {
                if (cursor->item[i] >= start && cursor->item[i] <= end) {
                    result_pointers.push_back(cursor->data_pointers[i]);
                }
                if (cursor->item[i] > end) {
                    return result_pointers;
                }
            }
            cursor = cursor->children[cursor->degree - 1];
        }
        return result_pointers;
    }

    std::optional<std::pair<int, int>> search(T data) {
        Node<T>* leaf_node = BPlusTreeSearch(this->root, data);
        if (leaf_node == nullptr) {
            return std::nullopt; // No encontrado
        }

        for (int i = 0; i < leaf_node->size; i++) {
            if (leaf_node->item[i] == data) {
                return leaf_node->data_pointers[i];
            }
        }
        return std::nullopt; // No encontrado en el nodo hoja
    }

    int find_index(T* arr, T data, int len) {
        int index = 0;
        for (int i = 0; i < len; i++) {
            if (data < arr[i]) {
                index = i;
                break;
            }
            if (i == len - 1) {
                index = len;
                break;
            }
        }
        return index;
    }

    T* item_insert(T* arr, T data, int len) {
        int index = find_index(arr, data, len);
        for (int i = len; i > index; i--) {
            arr[i] = arr[i - 1];
        }
        arr[index] = data;
        return arr;
    }

    Node<T>** child_insert(Node<T>** child_arr, Node<T>* child, int len, int index) {
        for (int i = len; i > index; i--) {
            child_arr[i] = child_arr[i - 1];
        }
        child_arr[index] = child;
        return child_arr;
    }

    Node<T>* child_item_insert(Node<T>* node, T data, Node<T>* child) {
        int item_index = 0;
        int child_index = 0;
        for (int i = 0; i < node->size; i++) {
            if (data < node->item[i]) {
                item_index = i;
                child_index = i + 1;
                break;
            }
            if (i == node->size - 1) {
                item_index = node->size;
                child_index = node->size + 1;
                break;
            }
        }
        for (int i = node->size; i > item_index; i--) {
            node->item[i] = node->item[i - 1];
        }
        for (int i = node->size + 1; i > child_index; i--) {
            node->children[i] = node->children[i - 1];
        }
        node->item[item_index] = data;
        node->children[child_index] = child;
        return node;
    }

    void InsertPar(Node<T>* par, Node<T>* child, T data) {
        Node<T>* cursor = par;
        if (cursor->size < this->degree - 1) {
            cursor = child_item_insert(cursor, data, child);
            cursor->size++;
        } else {
            auto* Newnode = new Node<T>(this->degree);
            Newnode->parent = cursor->parent;
            T* item_copy = new T[cursor->size + 1];
            for (int i = 0; i < cursor->size; i++) {
                item_copy[i] = cursor->item[i];
            }
            item_copy = item_insert(item_copy, data, cursor->size);
            Node<T>** child_copy = new Node<T>*[cursor->size + 2];
            for (int i = 0; i < cursor->size + 1; i++) {
                child_copy[i] = cursor->children[i];
            }
            child_copy[cursor->size + 1] = nullptr;
            child_copy = child_insert(child_copy, child, cursor->size + 1, find_index(item_copy, data, cursor->size + 1));
            cursor->size = (this->degree) / 2;
            if ((this->degree) % 2 == 0) {
                Newnode->size = (this->degree) / 2 - 1;
            } else {
                Newnode->size = (this->degree) / 2;
            }
            for (int i = 0; i < cursor->size; i++) {
                cursor->item[i] = item_copy[i];
                cursor->children[i] = child_copy[i];
                if (cursor->children[i]) cursor->children[i]->parent = cursor;
            }
            cursor->children[cursor->size] = child_copy[cursor->size];
            if (cursor->children[cursor->size]) cursor->children[cursor->size]->parent = cursor;
            for (int i = 0; i < Newnode->size; i++) {
                Newnode->item[i] = item_copy[cursor->size + i + 1];
                Newnode->children[i] = child_copy[cursor->size + i + 1];
                if (Newnode->children[i]) Newnode->children[i]->parent = Newnode;
            }
            Newnode->children[Newnode->size] = child_copy[cursor->size + Newnode->size + 1];
            if (Newnode->children[Newnode->size]) Newnode->children[Newnode->size]->parent = Newnode;
            T paritem = item_copy[this->degree / 2];
            delete[] item_copy;
            delete[] child_copy;
            if (cursor->parent == nullptr) {
                auto* Newparent = new Node<T>(this->degree);
                cursor->parent = Newparent;
                Newnode->parent = Newparent;
                Newparent->item[0] = paritem;
                Newparent->size++;
                Newparent->children[0] = cursor;
                Newparent->children[1] = Newnode;
                this->root = Newparent;
            } else {
                InsertPar(cursor->parent, Newnode, paritem);
            }
        }
    }

    void insert(T data, std::pair<int, int> rec_ptr) {
        if (this->root == nullptr) {
            this->root = new Node<T>(this->degree);
            this->root->is_leaf = true;
            this->root->item[0] = data;
            this->root->data_pointers[0] = rec_ptr;
            this->root->size = 1;
            return;
        }
        
        Node<T>* cursor = BPlusTreeRangeSearch(this->root, data);
        
        if (cursor->size < (this->degree - 1)) {
            int index = find_index(cursor->item, data, cursor->size);
            for (int i = cursor->size; i > index; i--) {
                cursor->item[i] = cursor->item[i - 1];
                cursor->data_pointers[i] = cursor->data_pointers[i - 1];
            }
            cursor->item[index] = data;
            cursor->data_pointers[index] = rec_ptr;
            cursor->size++;
        } else {
            T* temp_keys = new T[degree];
            std::pair<int, int>* temp_pointers = new std::pair<int, int>[degree];

            for (int i = 0; i < degree - 1; i++) {
                temp_keys[i] = cursor->item[i];
                temp_pointers[i] = cursor->data_pointers[i];
            }

            int index = find_index(temp_keys, data, degree - 1);
            for (int i = degree - 1; i > index; i--) {
                temp_keys[i] = temp_keys[i - 1];
                temp_pointers[i] = temp_pointers[i - 1];
            }
            temp_keys[index] = data;
            temp_pointers[index] = rec_ptr;

            auto* Newnode = new Node<T>(this->degree);
            Newnode->is_leaf = true;
            Newnode->parent = cursor->parent;

            cursor->size = degree / 2;
            Newnode->size = degree - (degree / 2);

            for (int i = 0; i < cursor->size; i++) {
                cursor->item[i] = temp_keys[i];
                cursor->data_pointers[i] = temp_pointers[i];
            }
            for (int i = 0; i < Newnode->size; i++) {
                Newnode->item[i] = temp_keys[cursor->size + i];
                Newnode->data_pointers[i] = temp_pointers[cursor->size + i];
            }

            Newnode->children[degree - 1] = cursor->children[degree - 1];
            cursor->children[degree - 1] = Newnode;

            delete[] temp_keys;
            delete[] temp_pointers;

            T paritem = Newnode->item[0];
            if (cursor->parent == nullptr) {
                auto* Newparent = new Node<T>(this->degree);
                cursor->parent = Newparent;
                Newnode->parent = Newparent;
                Newparent->item[0] = paritem;
                Newparent->size = 1;
                Newparent->children[0] = cursor;
                Newparent->children[1] = Newnode;
                this->root = Newparent;
            } else {
                InsertPar(cursor->parent, Newnode, paritem);
            }
        }
    }

    // *** FUNCIÓN Removepar() COMPLETAMENTE REESCRITA ***
    void Removepar(Node<T>* node_to_delete, T key_to_delete, Node<T>* parent) {
        if (parent == nullptr) return;

        // Find the index of the key to delete in the parent node.
        int key_idx = -1;
        for (int i = 0; i < parent->size; ++i) {
            if (parent->item[i] == key_to_delete) {
                key_idx = i;
                break;
            }
        }

        // Find the index of the child pointer to delete.
        // The child to delete is always to the right of the key to delete.
        int child_idx = key_idx + 1;

        // Remove key and child pointer
        for (int i = key_idx; i < parent->size - 1; ++i) {
            parent->item[i] = parent->item[i + 1];
        }
        for (int i = child_idx; i < parent->size; ++i) {
            parent->children[i] = parent->children[i + 1];
        }
        parent->size--;

        // Check for underflow in the parent node
        int min_keys_internal = std::ceil((double)degree / 2.0) - 1;
        if (parent->size >= min_keys_internal || parent == root) {
            return; // No underflow or parent is root
        }
        
        // Underflow handling
        Node<T>* grandparent = parent->parent;
        if (grandparent == nullptr) return;

        // Find parent's position in grandparent
        int parent_idx_in_gp = -1;
        for(int i = 0; i <= grandparent->size; ++i) {
            if (grandparent->children[i] == parent) {
                parent_idx_in_gp = i;
                break;
            }
        }
        
        // Try to borrow from left sibling
        if (parent_idx_in_gp > 0) {
            Node<T>* left_sibling = grandparent->children[parent_idx_in_gp - 1];
            if (left_sibling->size > min_keys_internal) {
                // Borrow from left
                T key_from_gp = grandparent->item[parent_idx_in_gp - 1];
                T key_from_sibling = left_sibling->item[left_sibling->size - 1];
                Node<T>* child_from_sibling = left_sibling->children[left_sibling->size];

                // Move key from grandparent to parent
                item_insert(parent->item, key_from_gp, parent->size);
                parent->size++;
                // Move child from sibling to parent
                child_insert(parent->children, child_from_sibling, parent->size, 0);
                if (child_from_sibling) child_from_sibling->parent = parent;

                // Update grandparent key
                grandparent->item[parent_idx_in_gp - 1] = key_from_sibling;
                left_sibling->size--;
                return;
            }
        }

        // Try to borrow from right sibling
        if (parent_idx_in_gp < grandparent->size) {
            Node<T>* right_sibling = grandparent->children[parent_idx_in_gp + 1];
            if (right_sibling->size > min_keys_internal) {
                // Borrow from right
                T key_from_gp = grandparent->item[parent_idx_in_gp];
                T key_from_sibling = right_sibling->item[0];
                Node<T>* child_from_sibling = right_sibling->children[0];

                // Move key from grandparent to parent
                parent->item[parent->size] = key_from_gp;
                parent->size++;
                // Move child from sibling to parent
                parent->children[parent->size] = child_from_sibling;
                if (child_from_sibling) child_from_sibling->parent = parent;
                
                // Update grandparent key
                grandparent->item[parent_idx_in_gp] = key_from_sibling;
                
                // Shift keys/children in right sibling
                for(int i = 0; i < right_sibling->size - 1; ++i) {
                    right_sibling->item[i] = right_sibling->item[i + 1];
                    right_sibling->children[i] = right_sibling->children[i + 1];
                }
                right_sibling->children[right_sibling->size - 1] = right_sibling->children[right_sibling->size];
                right_sibling->size--;
                return;
            }
        }
        
        // Merge with a sibling
        if (parent_idx_in_gp > 0) { // Merge with left sibling
            Node<T>* left_sibling = grandparent->children[parent_idx_in_gp - 1];
            T key_from_gp = grandparent->item[parent_idx_in_gp - 1];
            
            left_sibling->item[left_sibling->size] = key_from_gp;
            left_sibling->size++;
            
            for(int i = 0; i < parent->size; ++i) {
                left_sibling->item[left_sibling->size] = parent->item[i];
                left_sibling->children[left_sibling->size] = parent->children[i];
                if(parent->children[i]) parent->children[i]->parent = left_sibling;
                left_sibling->size++;
            }
            left_sibling->children[left_sibling->size] = parent->children[parent->size];
            if(parent->children[parent->size]) parent->children[parent->size]->parent = left_sibling;

            Removepar(left_sibling, key_from_gp, grandparent);
            delete parent;
        } else { // Merge with right sibling
            Node<T>* right_sibling = grandparent->children[parent_idx_in_gp + 1];
            T key_from_gp = grandparent->item[parent_idx_in_gp];

            parent->item[parent->size] = key_from_gp;
            parent->size++;

            for(int i = 0; i < right_sibling->size; ++i) {
                parent->item[parent->size] = right_sibling->item[i];
                parent->children[parent->size] = right_sibling->children[i];
                if(right_sibling->children[i]) right_sibling->children[i]->parent = parent;
                parent->size++;
            }
            parent->children[parent->size] = right_sibling->children[right_sibling->size];
            if(right_sibling->children[right_sibling->size]) right_sibling->children[right_sibling->size]->parent = parent;
            
            Removepar(parent, key_from_gp, grandparent);
            delete right_sibling;
        }
    }

    void remove(T data) {
        if (this->root == nullptr) return;

        Node<T>* cursor = BPlusTreeRangeSearch(this->root, data);
        int del_index = -1;
        for (int i = 0; i < cursor->size; i++) {
            if (cursor->item[i] == data) { del_index = i; break; }
        }
        if (del_index == -1) return;

        T old_leaf_min_key = cursor->item[0];
        for (int i = del_index; i < cursor->size - 1; i++) {
            cursor->item[i] = cursor->item[i + 1];
        }
        cursor->item[cursor->size - 1] = T();
        cursor->size--;

        if (del_index == 0 && cursor->size > 0 && data == old_leaf_min_key) {
             updateParentRecursive(cursor, old_leaf_min_key, cursor->item[0]);
        }
        
        int min_keys_leaf = std::floor((double)(degree - 1) / 2.0);
        if (cursor->size >= min_keys_leaf || cursor == root) {
            if (root->size == 0) { // Handle tree becoming empty
                delete root;
                root = nullptr;
            }
            return;
        }

        // Underflow in leaf
        Node<T>* parent = cursor->parent;
        int sib_index = -1;
        for (int i = 0; i <= parent->size; i++) {
            if (cursor == parent->children[i]) { sib_index = i; break; }
        }

        // Try to borrow from left sibling
        if (sib_index > 0) {
            Node<T>* left_sibling = parent->children[sib_index - 1];
            if (left_sibling->size > min_keys_leaf) {
                T borrowed_key = left_sibling->item[left_sibling->size - 1];
                left_sibling->size--;
                item_insert(cursor->item, borrowed_key, cursor->size);
                cursor->size++;
                parent->item[sib_index - 1] = cursor->item[0];
                return;
            }
        }

        // Try to borrow from right sibling
        if (sib_index < parent->size) {
            Node<T>* right_sibling = parent->children[sib_index + 1];
            if (right_sibling->size > min_keys_leaf) {
                T borrowed_key = right_sibling->item[0];
                for (int i = 0; i < right_sibling->size - 1; i++) {
                    right_sibling->item[i] = right_sibling->item[i + 1];
                }
                right_sibling->size--;
                cursor->item[cursor->size] = borrowed_key;
                cursor->size++;
                parent->item[sib_index] = right_sibling->item[0];
                return;
            }
        }

        // Merge with a sibling
        if (sib_index > 0) { // Merge with left
            Node<T>* left_sibling = parent->children[sib_index - 1];
            for (int i = 0; i < cursor->size; i++) {
                left_sibling->item[left_sibling->size + i] = cursor->item[i];
            }
            left_sibling->size += cursor->size;
            left_sibling->children[degree - 1] = cursor->children[degree - 1];
            
            Removepar(left_sibling, parent->item[sib_index - 1], parent);
            delete cursor;
        } else { // Merge with right
            Node<T>* right_sibling = parent->children[sib_index + 1];
            for (int i = 0; i < right_sibling->size; i++) {
                cursor->item[cursor->size] = right_sibling->item[i];
                cursor->size++;
            }
            cursor->children[degree - 1] = right_sibling->children[degree - 1];
            
            Removepar(cursor, parent->item[sib_index], parent);
            delete right_sibling;
        }
        
        // Final check for root collapse
        if (this->root != nullptr && !this->root->is_leaf && this->root->size == 0) {
            Node<T>* old_root = this->root;
            this->root = old_root->children[0];
            if (this->root != nullptr) this->root->parent = nullptr;
            delete old_root;
        }
    }


    void clear(Node<T>* cursor) {
        if (cursor != nullptr) {
            if (!cursor->is_leaf) {
                for (int i = 0; i <= cursor->size; i++) {
                    clear(cursor->children[i]);
                }
            }
            delete cursor;
        }
    }

    void bpt_print() { print(this->root); }
    void print(Node<T>* cursor) {
        if (cursor != NULL) {
            for (int i = 0; i < cursor->size; ++i) { std::cout << cursor->item[i] << " "; }
            std::cout << "\n";
            if (!cursor->is_leaf) {
                for (int i = 0; i < cursor->size + 1; ++i) { print(cursor->children[i]); }
            }
        }
    }
    
    // ... (Las funciones de impresión y generación de DOT permanecen sin cambios)
    void printLevelOrder() {
        if (root == nullptr) {
            std::cout << "Tree is empty." << std::endl;
            return;
        }
        std::queue<std::pair<Node<T>*, int>> q;
        q.push({root, 0});
        int currentLevel = 0;
        std::cout << "\nB+ Tree Level Order Traversal:" << std::endl;
        while (!q.empty()) {
            Node<T>* node = q.front().first;
            int level = q.front().second;
            q.pop();
            if (level > currentLevel) {
                std::cout << std::endl;
                currentLevel = level;
            }
            std::cout << "Level " << level << " [";
            for (int i = 0; i < node->size; ++i) {
                std::cout << node->item[i] << " ";
            }
            std::cout << "] ";
            if (!node->is_leaf) {
                for (int i = 0; i <= node->size; ++i) {
                    if (node->children[i] != nullptr) {
                        q.push({node->children[i], level + 1});
                    }
                }
            }
        }
        std::cout << std::endl;
    }

    void generateDot(Node<T>* node, std::ostream& os, std::map<Node<T>*, int>& node_ids, int& id_counter) {
        if (node == nullptr) return;
        int current_id;
        if (node_ids.find(node) == node_ids.end()) {
            current_id = id_counter++;
            node_ids[node] = current_id;
        } else {
            current_id = node_ids[node];
        }
        os << "    node" << current_id << " [label=\"";
        if (!node->is_leaf) {
            for (std::size_t i = 0; i < node->size; ++i) {
                os << "<p" << i << "> | " << node->item[i] << " | ";
            }
            os << "<p" << node->size << ">";
            os << "\", shape=record, style=filled, fillcolor=\"#DDEEFF\"];" << std::endl;
        } else {
            for (std::size_t i = 0; i < node->size; ++i) {
                os << node->item[i];
                if (i < node->size - 1) os << " | ";
            }
            os << "\", shape=box, style=\"filled,rounded\", fillcolor=\"#FFFFCC\"];" << std::endl;
        }
        if (!node->is_leaf) {
            for (std::size_t i = 0; i <= node->size; ++i) {
                Node<T>* child = node->children[i];
                if (child != nullptr) {
                    generateDot(child, os, node_ids, id_counter);
                    int child_id = node_ids[child];
                    os << "    node" << current_id << ":p" << i << " -> node" << child_id << ";" << std::endl;
                }
            }
        }
    }

    void generateLeafLinks(std::ostream& os, std::map<Node<T>*, int>& node_ids) {
        Node<T>* current = root;
        if (current == nullptr) return;
        while (!current->is_leaf) {
            current = current->children[0];
        }
        while (current != nullptr) {
            Node<T>* next_node = current->children[current->degree - 1];
            if (next_node != nullptr) {
                if (node_ids.count(current) && node_ids.count(next_node)) {
                    int current_id = node_ids[current];
                    int next_id = node_ids[next_node];
                    os << "    node" << current_id << " -> node" << next_id << " [constraint=false, style=dashed, color=blue, arrowhead=normal];" << std::endl;
                }
            }
            current = next_node;
        }
    }

    void generateDotFile(const std::string& filename = "bplus_tree.dot") {
        std::ofstream os(filename);
        if (!os.is_open()) {
            std::cerr << "Error: Could not open file " << filename << " for writing." << std::endl;
            return;
        }
        os << "digraph BPlusTree {" << std::endl;
        os << "    graph [rankdir=TB];" << std::endl;
        os << "    node [fontname=\"Arial\", fontsize=10];" << std::endl;
        std::map<Node<T>*, int> node_ids;
        int id_counter = 0;
        if(root != nullptr) generateDot(root, os, node_ids, id_counter);
        generateLeafLinks(os, node_ids);
        os << "}" << std::endl;
        os.close();
        std::cout << "DOT file '" << filename << "' generated successfully." << std::endl;
    }
};