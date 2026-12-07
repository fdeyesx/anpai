#pragma once
#include <iostream>
#include <memory>
#include "errors.hpp"

template <typename T>
class List;

template <typename T>
struct Node {
    T value; 
    std::unique_ptr<Node<T>> next; 
    Node<T>* prev;

    Node(const T& val, Node<T>* n = nullptr, Node<T>* p = nullptr) :value(val), next(n), prev(p) {}
};

template <typename T>
class Listiterator {
public:
    Node<T>* current;
    Listiterator() { current = nullptr; }
    ~Listiterator() {}
    T& operator*() const { return current->value; }
    bool operator==(const Listiterator& l2) { return current == l2.current; }
    bool operator!=(const Listiterator& l2) { return current != l2.current; }
    Listiterator<T>& operator=(const Listiterator& l2) { current = l2.current; return *this; }
    Listiterator<T>& operator++() { current = current->next; return *this; }

    friend class List<T>;
};

template <typename T>
class List {
protected:
    std::shared_ptr<Node<T>> head; 
    Node<T>* end; 
    int count;

public:
    List() { head = nullptr; end = nullptr; count = 0; }
    List(Node<T>* begin) : head(begin), end(nullptr), count(0) {
        for (Node<T>* cur = begin; cur != nullptr; cur = cur->next) {
            end = cur;
            count++;
        }
    }

    virtual ~List() = default;

    List(const List& list) {
        if (list.head == nullptr) throw EmptyContainer();
        head = nullptr; end = nullptr;
        count = 0;
        auto copy = list.head.get();
        while (copy != nullptr) {
            push_back(copy->value);
            copy = copy->next;
        }
    }

    List(List&& list){
        head = std::move(list.head);
        end = list.end;
        count = list.count;

        list.end = nullptr;
        list.count = 0;
    }

    friend class Listiterator<T>;

    const List& operator= (const List& list) {
        if (this == &list) throw SelfAssignment();

        List<T> tmp(list);
        *this = std::move(tmp);
        return *this;
    }

    List& operator=(List&& list){
        if (this == &list) return *this;
        head.reset();

        head = std::move(list.head);
        end = list.end;
        count = list.count;
        
        list.end = nullptr;
        list.count = 0;
        return *this;
    }

    void push_front(T value) {
        auto node = std::make_unique<Node<T>>(value);
        node->next = std::move(head);
        if(node->next){
            node->next->prev = node.get();
        } else {
            end = node.get();
        }
        
        head = std::move(node);
        count++;
    }

    void push_back(T value) {
        auto node = std::make_unique<Node<T>>(value);
        node->prev = end;

        if (end != nullptr){
            end->next = std::move(node);
            end = end->next.get();
        } else {
            head = std::move(node);
            end = head.get();
        }
        count++;
    }

    friend std::istream& operator>> (std::istream& in, List& list) {
        int n; in >> n;
        list.clear();
        for (int i = 0; i < n; i++) {
            T value; in >> value;
            list.push_back(value);
        }
        return in;
    }

    T pop_front() {
        if (head == nullptr) throw EmptyContainer();
        T value = head->value;
        head = std::move(head->next);
        if (head != nullptr) head->prev = nullptr;
        else end = nullptr;
        count--;
        return value;
    }

    T pop_back() {
        if (end == nullptr) throw EmptyContainer();
        T value = end->value;

        if (end->prev != nullptr){
            auto new_end = end->prev;
            new_end->next.reset();
            end = new_end;
        } else {
            head.reset();
            end = nullptr;
        }
        count--;
        return value;
    }

    friend std::ostream& operator<< (std::ostream& out, List& list) {
        auto cur = list.head.get;
        while (cur != nullptr) {
            out << cur->value << " -> ";
            cur = cur->next;
        }
        out << "NULL\n";
        return out;
    }

    void clear() {
        head.reset();
        end = nullptr;
        count = 0;
    }

    int getsize() const { return count; }
    Listiterator<T> begin() { Listiterator<T> it; it.current = head.get(); return it; }
    Listiterator<T> end_it() { Listiterator<T> it; it.current = nullptr; return it; }

    bool remove(T value) {
        auto cur = head.get();
        bool result = false;
        while (cur != nullptr && result == false) {
            if (cur->value == value && result == false) {
                if(cur->prev){
                    cur->prev->next = std::move(cur->next);
                    if (cur->prev->next) cur->prev->next->prev = cur->prev;
                    else end = cur->prev;
                } else {
                    head =  std::move(cur->next);
                    if (head) head->prev = nullptr;
                    else end = nullptr;
                }
                count--;
                result = true;
            }
            else {
                cur = cur->next.get();
            }
        }
        return result;
    }

    void moveUp(T value) {
        auto cur = head.get();
        int flag = 0;
        while (cur != nullptr && flag == 0) {
            if (cur->value == value && flag == 0) {
                if (cur->prev != nullptr) {
                    T temp = cur->value;
                    cur->value = cur->prev->value;
                    cur->prev->value = temp;
                }
                flag = 1;
            }
            cur = cur->next.get();
        }
    }

    void moveDown(T value) {
        auto cur = head;
        int flag = 0;
        while (cur != nullptr && flag == 0) {
            if (cur->value == value && flag == 0) {
                if (cur->next != nullptr) {
                    T temp = cur->value;
                    cur->value = cur->next->value;
                    cur->next->value = temp;
                }
                flag = 1;
            }
            cur = cur->next.get();
        }
    }
};
