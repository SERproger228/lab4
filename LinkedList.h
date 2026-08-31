#pragma once
#include "exceptions.h"

template<class T>
class LinkedList {
private:
    struct Node {
        T data;
        Node* next;
        explicit Node(T d) : data(d), next(nullptr) {}
    };

    Node* head;
    Node* tail;
    int length;

    void clear();

public:
    LinkedList(T* items, int count);
    LinkedList();
    LinkedList(const LinkedList<T>& other);
    ~LinkedList();

    T GetFirst() const;
    T GetLast() const;
    T Get(int index) const;
    LinkedList<T>* GetSubList(int startIndex, int endIndex) const;
    int GetLength() const;

    void Append(T item);
    void Prepend(T item);
    void InsertAt(T item, int index);
    LinkedList<T>* Concat(LinkedList<T>* other) const;
};

#include "LinkedList.tpp"
