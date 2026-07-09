#pragma once
#include "Stack.h"

template<class T>
Sequence<T>* Stack<T>::makeEmpty() const {
    if (backing == Backing::Array)
        return new MutableArraySequence<T>();
    return new MutableListSequence<T>();
}

template<class T>
Stack<T>::Stack(Backing backing) : items(nullptr), backing(backing) {
    items = makeEmpty();
}

template<class T>
Stack<T>::Stack(T* data, int count, Backing backing)
    : items(nullptr), backing(backing) {
    if (count < 0)
        throw InvalidArgument("Stack: count cannot be negative");
    items = makeEmpty();
    for (int i = 0; i < count; i++)
        items->Append(data[i]);
}

template<class T>
Stack<T>::Stack(const Stack<T>& other) : items(nullptr), backing(other.backing) {
    items = makeEmpty();
    for (int i = 0; i < other.items->GetLength(); i++)
        items->Append(other.items->Get(i));
}

template<class T>
Stack<T>& Stack<T>::operator=(const Stack<T>& other) {
    if (this == &other) return *this;
    Sequence<T>* copy = (other.backing == Backing::Array)
        ? static_cast<Sequence<T>*>(new MutableArraySequence<T>())
        : static_cast<Sequence<T>*>(new MutableListSequence<T>());
    for (int i = 0; i < other.items->GetLength(); i++)
        copy->Append(other.items->Get(i));
    delete items;
    items = copy;
    backing = other.backing;
    return *this;
}

template<class T>
Stack<T>::~Stack() {
    delete items;
}

template<class T>
void Stack<T>::Push(T item) {
    items->Append(item);
}

template<class T>
T Stack<T>::Pop() {
    int n = items->GetLength();
    if (n == 0)
        throw IndexOutOfRange("Pop: stack is empty");
    T value = items->GetLast();

    Sequence<T>* rest = makeEmpty();
    for (int i = 0; i < n - 1; i++)
        rest->Append(items->Get(i));
    delete items;
    items = rest;
    return value;
}

template<class T>
T Stack<T>::Top() const {
    if (items->GetLength() == 0)
        throw IndexOutOfRange("Top: stack is empty");
    return items->GetLast();
}

template<class T>
bool Stack<T>::IsEmpty() const {
    return items->GetLength() == 0;
}

template<class T>
int Stack<T>::GetLength() const {
    return items->GetLength();
}

template<class T>
T Stack<T>::Get(int index) const {
    return items->Get(index);
}

template<class T>
Stack<T>* Stack<T>::Map(T (*f)(T)) const {
    Stack<T>* result = new Stack<T>(makeEmpty(), backing);
    for (int i = 0; i < items->GetLength(); i++)
        result->items->Append(f(items->Get(i)));
    return result;
}

template<class T>
Stack<T>* Stack<T>::Where(bool (*f)(T)) const {
    Stack<T>* result = new Stack<T>(makeEmpty(), backing);
    for (int i = 0; i < items->GetLength(); i++)
        if (f(items->Get(i)))
            result->items->Append(items->Get(i));
    return result;
}

template<class T>
T Stack<T>::Reduce(T (*f)(T, T), T initial) const {
    return items->Reduce(f, initial);
}

template<class T>
Stack<T>* Stack<T>::Concat(const Stack<T>& other) const {
    Stack<T>* result = new Stack<T>(makeEmpty(), backing);
    for (int i = 0; i < items->GetLength(); i++)
        result->items->Append(items->Get(i));
    for (int i = 0; i < other.items->GetLength(); i++)
        result->items->Append(other.items->Get(i));
    return result;
}

template<class T>
Stack<T>* Stack<T>::GetSubsequence(int startIndex, int endIndex) const {
    int n = items->GetLength();
    if (startIndex < 0 || endIndex < 0 ||
        startIndex >= n || endIndex >= n || startIndex > endIndex)
        throw IndexOutOfRange("GetSubsequence: indices out of range");

    Stack<T>* result = new Stack<T>(makeEmpty(), backing);
    for (int i = startIndex; i <= endIndex; i++)
        result->items->Append(items->Get(i));
    return result;
}

template<class T>
Stack<T> Stack<T>::operator+(const Stack<T>& other) const {
    Stack<T> result(backing);
    for (int i = 0; i < items->GetLength(); i++)
        result.Push(items->Get(i));
    for (int i = 0; i < other.items->GetLength(); i++)
        result.Push(other.items->Get(i));
    return result;
}

template<class T>
bool Stack<T>::operator==(const Stack<T>& other) const {
    if (GetLength() != other.GetLength()) return false;
    for (int i = 0; i < GetLength(); i++)
        if (items->Get(i) != other.items->Get(i)) return false;
    return true;
}

template<class T>
bool Stack<T>::ContainsSubsequence(const Stack<T>& sub) const {
    int n = items->GetLength();
    int m = sub.items->GetLength();
    if (m == 0) return true;
    if (m > n) return false;

    for (int i = 0; i + m <= n; i++) {
        bool match = true;
        for (int j = 0; j < m; j++) {
            if (items->Get(i + j) != sub.items->Get(j)) {
                match = false;
                break;
            }
        }
        if (match) return true;
    }
    return false;
}
