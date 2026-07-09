#pragma once
#include "LinkedList.h"

template<class T>
void LinkedList<T>::clear() {
    Node* curr = head;
    while (curr) {
        Node* next = curr->next;
        delete curr;
        curr = next;
    }
    head = tail = nullptr;
    length = 0;
}

template<class T>
LinkedList<T>::LinkedList(T* items, int count) : head(nullptr), tail(nullptr), length(0) {
    if (count < 0) throw InvalidArgument("Count cannot be negative");
    for (int i = 0; i < count; i++) Append(items[i]);
}

template<class T>
LinkedList<T>::LinkedList() : head(nullptr), tail(nullptr), length(0) {}

template<class T>
LinkedList<T>::LinkedList(const LinkedList<T>& other) : head(nullptr), tail(nullptr), length(0) {
    Node* curr = other.head;
    while (curr) { Append(curr->data); curr = curr->next; }
}

template<class T>
LinkedList<T>::~LinkedList() { clear(); }

template<class T>
T LinkedList<T>::GetFirst() const {
    if (!head) throw IndexOutOfRange("List is empty");
    return head->data;
}

template<class T>
T LinkedList<T>::GetLast() const {
    if (!tail) throw IndexOutOfRange("List is empty");
    return tail->data;
}

template<class T>
T LinkedList<T>::Get(int index) const {
    if (index < 0 || index >= length)
        throw IndexOutOfRange("Index " + std::to_string(index) + " out of range");
    Node* curr = head;
    for (int i = 0; i < index; i++) curr = curr->next;
    return curr->data;
}

template<class T>
LinkedList<T>* LinkedList<T>::GetSubList(int startIndex, int endIndex) const {
    if (startIndex < 0 || endIndex < 0 ||
        startIndex >= length || endIndex >= length ||
        startIndex > endIndex)
        throw IndexOutOfRange("GetSubList: indices out of range");
    auto* result = new LinkedList<T>();
    Node* curr = head;
    for (int i = 0; i <= endIndex; i++) {
        if (i >= startIndex) result->Append(curr->data);
        curr = curr->next;
    }
    return result;
}

template<class T>
int LinkedList<T>::GetLength() const { return length; }

template<class T>
void LinkedList<T>::Append(T item) {
    Node* node = new Node(item);
    if (!head) { head = tail = node; }
    else { tail->next = node; tail = node; }
    length++;
}

template<class T>
void LinkedList<T>::Prepend(T item) {
    Node* node = new Node(item);
    node->next = head;
    head = node;
    if (!tail) tail = head;
    length++;
}

template<class T>
void LinkedList<T>::InsertAt(T item, int index) {
    if (index < 0 || index > length)
        throw IndexOutOfRange("InsertAt: index " + std::to_string(index) + " out of range");
    if (index == 0) { Prepend(item); return; }
    if (index == length) { Append(item); return; }
    Node* curr = head;
    for (int i = 0; i < index - 1; i++) curr = curr->next;
    Node* node = new Node(item);
    node->next = curr->next;
    curr->next = node;
    length++;
}

template<class T>
LinkedList<T>* LinkedList<T>::Concat(LinkedList<T>* other) const {
    auto* result = new LinkedList<T>(*this);
    Node* curr = other->head;
    while (curr) { result->Append(curr->data); curr = curr->next; }
    return result;
}
