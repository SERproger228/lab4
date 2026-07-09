#pragma once
#include "Sequence.h"

template<class T>
Sequence<T>* Sequence<T>::Map(T (*f)(T)) const {
    Sequence<T>* result = EmptyClone();
    for (int i = 0; i < GetLength(); i++)
        result->AppendInternal(f(Get(i)));
    return result;
}

template<class T>
Sequence<T>* Sequence<T>::Where(bool (*f)(T)) const {
    Sequence<T>* result = EmptyClone();
    for (int i = 0; i < GetLength(); i++)
        if (f(Get(i))) result->AppendInternal(Get(i));
    return result;
}

template<class T>
T Sequence<T>::Reduce(T (*f)(T, T), T initial) const {
    if (GetLength() == 0)
        throw InvalidArgument("Cannot reduce empty sequence");
    T result = initial;
    for (int i = 0; i < GetLength(); i++)
        result = f(result, Get(i));
    return result;
}
