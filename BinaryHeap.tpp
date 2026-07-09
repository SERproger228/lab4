#pragma once

#include "BinaryHeap.h"

template<class T>
BinaryHeap<T>::BinaryHeap(bool (*comparator)(T, T))
    : data(new T[4]), size(0), capacity(4), higherPriority(comparator) {
    if (comparator == nullptr)
        throw InvalidArgument("BinaryHeap: comparator is null");
}

template<class T>
BinaryHeap<T>::BinaryHeap(const BinaryHeap<T>& other)
    : data(new T[other.capacity]), size(other.size),
      capacity(other.capacity), higherPriority(other.higherPriority) {
    for (int i = 0; i < size; i++)
        data[i] = other.data[i];
}

template<class T>
BinaryHeap<T>& BinaryHeap<T>::operator=(const BinaryHeap<T>& other) {
    if (this == &other)
        return *this;
    T* copy = new T[other.capacity];
    for (int i = 0; i < other.size; i++)
        copy[i] = other.data[i];
    delete[] data;
    data = copy;
    size = other.size;
    capacity = other.capacity;
    higherPriority = other.higherPriority;
    return *this;
}

template<class T>
BinaryHeap<T>::~BinaryHeap() {
    delete[] data;
}

template<class T>
void BinaryHeap<T>::ensureCapacity(int needed) {
    if (capacity >= needed)
        return;
    int newCapacity = capacity;
    while (newCapacity < needed)
        newCapacity *= 2;
    T* newData = new T[newCapacity];
    for (int i = 0; i < size; i++)
        newData[i] = data[i];
    delete[] data;
    data = newData;
    capacity = newCapacity;
}

template<class T>
void BinaryHeap<T>::swapItems(int first, int second) {
    T tmp = data[first];
    data[first] = data[second];
    data[second] = tmp;
}

template<class T>
void BinaryHeap<T>::siftUp(int index) {
    while (index > 0) {
        int parent = (index - 1) / 2;
        if (!higherPriority(data[index], data[parent]))
            return;
        swapItems(index, parent);
        index = parent;
    }
}

template<class T>
void BinaryHeap<T>::siftDown(int index) {
    while (true) {
        int left = index * 2 + 1;
        int right = index * 2 + 2;
        int best = index;

        if (left < size && higherPriority(data[left], data[best]))
            best = left;
        if (right < size && higherPriority(data[right], data[best]))
            best = right;
        if (best == index)
            return;

        swapItems(index, best);
        index = best;
    }
}

template<class T>
void BinaryHeap<T>::Insert(T item) {
    ensureCapacity(size + 1);
    data[size] = item;
    siftUp(size);
    size += 1;
}

template<class T>
T BinaryHeap<T>::ExtractTop() {
    if (size == 0)
        throw IndexOutOfRange("BinaryHeap: heap is empty");
    T top = data[0];
    size -= 1;
    if (size > 0) {
        data[0] = data[size];
        siftDown(0);
    }
    return top;
}

template<class T>
T BinaryHeap<T>::PeekTop() const {
    if (size == 0)
        throw IndexOutOfRange("BinaryHeap: heap is empty");
    return data[0];
}

template<class T>
int BinaryHeap<T>::GetSize() const {
    return size;
}

template<class T>
bool BinaryHeap<T>::IsEmpty() const {
    return size == 0;
}
