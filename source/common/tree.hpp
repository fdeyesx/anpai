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
		Array<std::unique_ptr<Node>> children;

		Node(T val) { value = val; }
	};

	std::unique_ptr<Node> root;

public:
	Tree() { root = nullptr; }
	virtual ~Tree() = default;

	Tree(const Tree& other) {
        root = copyNode(other.root.get());
    }

	Tree(Tree&& other) {
        root = std::move(other.root.get());
    }

	Tree& operator=(const Tree& other) {
        if (this == &other) return *this;
		root = copyNode(other.root.get());
        
        return *this;
    }

	Tree& operator=(Tree&& other) {
        if (this == &other) return *this;
        root = std::move(other.root);
    
        return *this;
    }

	Node* addChild(T parentValue, T childvalue) {
		if (root == nullptr) {
			root = std::make_unique<Node>(parentValue);
		}

		Node* parent = findNode(root.get(), parentValue);
		if (parent == nullptr) return nullptr;

		auto node = std::make_unique<Node>(childvalue);
		Node* raw = node.get();
		parent->children.push_back(std::move(node));
		return raw;
	}

	Node* addRootNode(T value) {
		if (root == nullptr) root = std::make_unique<Node>(value);
		return root.get();
	}

	Node* findNode(Node* node, T value) {
		if (node == nullptr) return nullptr;
		if (node->value == value) return node;

		for (int i = 0; i < node->children.getsize(); i++) {
			Node* found = findNode(node->children[i].get(), value);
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
			Node* found = findParent(node->children[i].get(), value);
			if (found) return found;
		}
		return nullptr;
	}

	bool contains(T value) {
		return findNode(root.get(), value) != nullptr;
	}

	Node* getRoot() const { return root.get(); }

	void clear(Node* node) {
		root.reset();
	}

	bool remove(T value) {
		if (root == nullptr) return false;

		if (root->value == value) {
			root.reset();
			return true;
		}

		Node* parent = findParent(root.get(), value);
		if (parent == nullptr) return false;

		bool result = false;

		for (int i = 0; i < parent->children.getsize() && result == false; i++) {
			if (parent->children[i]->value == value) {
				for (int j = i; j < parent->children.getsize() - 1; j++) {
					parent->children[j] = std::move(parent->children[j+1]);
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
    	return copyNode(node).release();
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
            countDue(node->children[i].get(), today, total, done);
        }
	}

	std::unique_ptr<Node> copyNode(const Node* node){
		if (node == nullptr) return nullptr;

		auto newNode = std::make_unique<Node>(node->value);

        for (int i = 0; i < node->children.getsize(); ++i) {
            newNode->children.push_back(copyNode(node->children[i].get()));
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
