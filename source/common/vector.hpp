#pragma once
#include <iostream>
#include "errors.hpp"
using namespace std;

template <typename T>
class Array;

template <typename T>
class Arrayiterator {
public:
    T* current; int size;
    Arrayiterator() { current = nullptr; }
    ~Arrayiterator() {}
    T& operator*() const { return *current; }
    bool operator==(const Arrayiterator& l2) { return current == l2.current; }
    bool operator!=(const Arrayiterator& l2) { return current != l2.current; }
    Arrayiterator& operator=(const Arrayiterator& l2) { current = l2.current; size = l2.size; return *this; }
    Arrayiterator& operator++() { current = current + 1; return *this; }

    Arrayiterator operator+(int n) { Arrayiterator it; it.current = current + n; return it; }
    Arrayiterator operator-(int n) { Arrayiterator it; it.current = current - n; return it; }

    int operator-(const Arrayiterator& l2) { return current - l2.current; }

    bool operator<(const Arrayiterator& l2) { return current < l2.current; }
    bool operator<=(const Arrayiterator& l2) { return current <= l2.current; }
    bool operator>(const Arrayiterator& l2) { return current > l2.current; }
    bool operator>=(const Arrayiterator& l2) { return current >= l2.current; }

    T& operator[](int n) { return current[n]; }
    T* operator->() const { return current; }
    friend class Array<T>;
};

template <typename T>
class Array {
protected:
    int size = 0; int capacity = 10; 
    std::unique_ptr<T[]> data;

    void resize() {
        capacity *= 2;
        auto tmp = std::make_unique<T[]>(capacity);
        for (int i = 0; i < size; i++) tmp[i] = std::move(data[i]);
        data = std::move(tmp);
    }

    void merge(int left, int right, int mid) {
        int n1 = mid - left + 1; int n2 = right - mid;
        auto t1 = std::make_unique<T[]>(n1);
        auto t2 = std::make_unique<T[]>(n2);

        Arrayiterator<T> array_l; array_l.current = data.get() + left;
        Arrayiterator<T> array_r; array_r.current = data.get() + mid + 1;

        Arrayiterator<T> t1_i; t1_i.current = t1.get();
        Arrayiterator<T> t2_i; t2_i.current = t2.get();

        for (int i = 0; i < n1; i++) t1[i] = array_l[i];
        for (int i = 0; i < n2; i++) t2[i] = array_r[i];

        t1_i.current = t1.get(); t2_i.current = t2.get();
        Arrayiterator<T> t1_end = t1_i + n1; Arrayiterator<T> t2_end = t2_i + n2;
        Arrayiterator<T> res_it; res_it.current = data.get() + left;

        while (t1_i < t1_end && t2_i < t2_end) {
            if (*t1_i <= *t2_i) {
                *res_it = *t1_i;
                ++t1_i;
            }
            else if (*t1_i > *t2_i) {
                *res_it = *t2_i;
                ++t2_i;
            }
            ++res_it;
        }

        while (t1_i < t1_end) {
            *res_it = *t1_i;
            ++t1_i; ++res_it;
        }
        while (t2_i < t2_end) {
            *res_it = *t2_i;
            ++t2_i; ++res_it;
        }
    }

    void merge_sort(int left, int right) {
        if (left >= right) return;
        int middle = left + (right - left) / 2;

        merge_sort(left, middle); merge_sort(middle + 1, right); merge(left, right, middle);
    }

public:
    using iterator = Arrayiterator<T>;
    Array() { data = std::make_unique<T[]>(capacity); }
    virtual ~Array() = default;

    Arrayiterator<T> begin() {
        Arrayiterator<T> it; 
        it.current = data.get(); 
        it.size = size; 
        return it; 
    }
    Arrayiterator<T> end() { 
        Arrayiterator<T> it; 
        it.current = data.get() + size;
        it.size = size;
        return it; 
    }

    Array(const Array& arr){
        size = arr.size;
        capacity = arr.capacity;
        data = std::make_unique<T[]>(capacity);
        for (int i = 0;i<size;i++) data[i] = arr.data[i];
    }

    Array(Array&& arr){
        size = arr.size;
        capacity = arr.capacity;
        data = std::move(arr.data);

        arr.size = 0;
        arr.capacity = 0;
    }

    Array& operator=(Array&& arr) {
        if (this == &arr) return *this;

        size = arr.size;
        capacity = arr.capacity;
        data = std::move(arr.data);
        
        arr.size = 0;
        arr.capacity = 0;

        return *this;
    }

    T& operator[](int index) { return data[index]; }
    const T& operator[](int index) const { return data[index]; }

    Array& operator=(const Array& arr) {
        if (this == &arr) throw SelfAssignment();
        
        int new_capacity = (arr.capacity > arr.size) ? arr.capacity : arr.size;
        auto newdata = std::make_unique<T[]>(new_capacity);

        for (int i = 0; i < arr.size; i++) {
            newdata[i] = arr.data[i];
        }
        
        data = std::move(newdata);
        size = arr.size;
        capacity = new_capacity;

        return *this;
    }

    T pop_back() {
        return size == 0 ? throw EmptyContainer() : std::move(data[--size]);
    }

    T pop_front() {
        if (size == 0) throw EmptyContainer();
        T val = std::move(data[0]);
        for (int i = 0; i+1 < size; i++) data[i] = std::move(data[i + 1]);
        size--;
        return val;
    }

    virtual void push_back(T value) {
        if (size == capacity) resize();
        data[size++] = std::move(value);
    }

    virtual void push_front(T value) {
        if (size == capacity) resize();
        for (int i = size; i > 0; --i) data[i] = std::move(data[i - 1]);
        data[0] = std::move(value); size++;
    }

    void clear() {
        size = 0;
    }

    int getsize() const { return size; }

    void sort() {
        if (size > 1) merge_sort(0, size - 1);
    }
};;

template <typename T>
ostream& operator<< (ostream& out, const Array<T>& arr) {
    for (int i = 0; i < arr.getsize(); ++i) {
        out << arr[i];
        if (i + 1 < arr.getsize()) out << " ";
    }
    return out;
}

template <typename T>
istream& operator>> (istream& in, Array<T>& arr) {
    int n; in >> n;
    if (n < 0) throw NegativeSize();
    for (int i = 0; i < n; i++) {
        T value; in >> value;
        arr.push_back(value);
    }
    return in;
}
