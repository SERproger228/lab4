#pragma once
#include "DynamicArray.h"

template<class T>
DynamicArray<T>::DynamicArray(T* items, int count) : size(count) {
    if (count < 0) throw InvalidArgument("Count cannot be negative");
    data = size > 0 ? new T[size] : nullptr;
    for (int i = 0; i < size; i++) data[i] = items[i];
}

template<class T>
DynamicArray<T>::DynamicArray(int sz) : size(sz) {
    if (sz < 0) throw InvalidArgument("Size cannot be negative");
    data = size > 0 ? new T[size]() : nullptr;
}

template<class T>
DynamicArray<T>::DynamicArray(const DynamicArray<T>& other) : size(other.size) {
    data = size > 0 ? new T[size] : nullptr;
    for (int i = 0; i < size; i++) data[i] = other.data[i];
}

template<class T>
DynamicArray<T>::~DynamicArray() { delete[] data; }

template<class T>
T DynamicArray<T>::Get(int index) const {
    if (index < 0 || index >= size)
        throw IndexOutOfRange(
            "Index " + std::to_string(index) +
            " out of range [0, " + std::to_string(size) + ")");
    return data[index];
}

template<class T>
int DynamicArray<T>::GetSize() const { return size; }

template<class T>
void DynamicArray<T>::Set(int index, T value) {
    if (index < 0 || index >= size)
        throw IndexOutOfRange(
            "Index " + std::to_string(index) +
            " out of range [0, " + std::to_string(size) + ")");
    data[index] = value;
}


template<class T>
void DynamicArray<T>::Resize(int newSize) {
    if (newSize < 0) throw InvalidArgument("New size cannot be negative");
    if (newSize == size) return;

    T* newData = newSize > 0 ? new T[newSize]() : nullptr;
    int keep = newSize < size ? newSize : size;
    for (int i = 0; i < keep; i++) newData[i] = data[i];
    delete[] data;
    data = newData;
    size = newSize;
}
