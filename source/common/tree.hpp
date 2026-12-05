#pragma once
#include <iostream>
#include "errors.hpp"
#include "vector.hpp"
#include "types.hpp"

template <typename T>
class Tree {
protected:
	struct Node {
		T value;
		Array<Node*> children;

		Node(T val) { value = val; }
	};

	Node* root;

public:
	Tree() { root = nullptr; }
	virtual ~Tree() { clear(root); }

	Tree(const Tree& other) {
        root = copyNode(other.root);
    }

	Tree(Tree&& other) {
        root = other.root;
        other.root = nullptr; 
    }

	Tree& operator=(const Tree& other) {
        if (this == &other) return *this; 

        clearNode(root);
        root = copyNode(other.root);
        
        return *this;
    }

	Tree& operator=(Tree&& other) {
        if (this == &other) return *this;

        clearNode(root);
        root = other.root;
        other.root = nullptr;
        
        return *this;
    }

	Node* addChild(T parentValue, T childvalue) {
		if (root == nullptr) {
			root = new Node(parentValue);
		}

		Node* parent = findNode(root, parentValue);
		if (parent == nullptr) return nullptr;

		Node* node = new Node(childvalue);
		parent->children.push_back(node);
		return node;
	}

	Node* addRootNode(T value) {
		if (root == nullptr) root = new Node(value);
		return root;
	}

	Node* findNode(Node* node, T value) {
		if (node == nullptr) return nullptr;
		if (node->value == value) return node;

		for (int i = 0; i < node->children.getsize(); i++) {
			Node* found = findNode(node->children[i], value);
			if (found) return found;
		}
		return nullptr;
	}

	Node* findParent(Node* node, T value) {
		if (node == nullptr) return nullptr;

		for (int i = 0; i < node->children.getsize(); i++) {
			if (node->children[i]->value == value) return node;
		}
		for (int i = 0; i < node->children.getsize(); i++) {
			Node* found = findParent(node->children[i], value);
			if (found) return found;
		}
		return nullptr;
	}

	bool contains(T value) {
		return findNode(root, value) != nullptr;
	}

	Node* getRoot() const { return root; }

	void clear(Node* node) {
		if (node == nullptr) return;
		for (int i = 0; i < node->children.getsize(); ++i) {
			clear(node->children[i]);
		}
		delete node;
	}

	bool remove(T value) {
		if (root == nullptr) return false;

		if (root->value == value) {
			clear(root); root = nullptr;
			return true;
		}

		Node* parent = findParent(root, value);
		if (parent == nullptr) return false;

		bool result = false;

		for (int i = 0; i < parent->children.getsize() && result == false; i++) {
			if (parent->children[i]->value == value) {
				clear(parent->children[i]);
				for (int j = i; j < parent->children.getsize() - 1; j++) {
					parent->children[j] = parent->children[j + 1];
				}
				parent->children.pop_back();
				result = true;
			}
		}
		return result;
	}

	void getDueStats(const Date& today, int& total, int& done) {
        total = 0;
        done = 0;
        countDue(getRoot(), today, total, done);
    }

	Node* cloneNode(Node* node) {
    	if (node == nullptr) return nullptr;
		return new Node(*node);
	}

	friend class FileStorage;
private:
	void countDue(Node* node, const Date& today, int& total, int& done){
		if (node == nullptr) return;

		Task& task = node->value;
		if (task.id() != 0) {
			Date deadline = task.getDeadline();
			bool noDeadline = (deadline.year == 2026 && deadline.month == 1 && deadline.day == 1);

			if (!noDeadline && !(today < deadline)) { 
                total++;
                if (task.isDone()) done++;
            }
		}

		for (int i = 0; i < node->children.getsize(); ++i) {
            countDue(node->children[i], today, total, done);
        }
	}

	Node* copyNode(Node* node){
		if (node == nullptr) return nullptr;

		Node* newNode = new Node(node->value);

        for (int i = 0; i < node->children.getsize(); ++i) {
            newNode->children.push_back(copyNode(node->children[i]));
        }

        return newNode;
	}

	void clearNode(Node* node) {
        if (node == nullptr) return;

        for (int i = 0; i < node->children.getsize(); ++i) {
            clearNode(node->children[i]);
        }

        delete node;
    }
};
