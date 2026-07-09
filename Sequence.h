#pragma once
#include "exceptions.h"

template<class T>
class Sequence {
protected:

    virtual Sequence<T>* Instance() = 0;

    virtual Sequence<T>* Clone() const = 0;


    virtual Sequence<T>* EmptyClone() const = 0;

    virtual void AppendInternal(T item) = 0;
    virtual void PrependInternal(T item) = 0;
    virtual void InsertAtInternal(T item, int index) = 0;

public:
    virtual ~Sequence() = default;

    virtual T GetFirst() const = 0;
    virtual T GetLast() const = 0;
    virtual T Get(int index) const = 0;
    virtual Sequence<T>* GetSubsequence(int startIndex, int endIndex) const = 0;
    virtual int GetLength() const = 0;

    virtual Sequence<T>* Append(T item) = 0;
    virtual Sequence<T>* Prepend(T item) = 0;
    virtual Sequence<T>* InsertAt(T item, int index) = 0;
    virtual Sequence<T>* Concat(Sequence<T>* other) const = 0;

    Sequence<T>* Map(T (*f)(T)) const;
    Sequence<T>* Where(bool (*f)(T)) const;
    T Reduce(T (*f)(T, T), T initial) const;
};

#include "Sequence.tpp"
