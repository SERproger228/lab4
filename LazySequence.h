#pragma once

#include "ArraySequence.h"
#include "Cardinal.h"
#include "Generator.h"

template<class T>
class LazySequence {
private:
    Sequence<T>* materialized;
    IGeneratorRule<T>* rule;
    Cardinal length;

    void materializeTo(int index);
    Sequence<T>* materializeAllFinite();

    LazySequence(IGeneratorRule<T>* rule, Cardinal length);

public:
    LazySequence();
    LazySequence(T* items, int count);
    explicit LazySequence(Sequence<T>* seq);
    LazySequence(T (*rule)(const Sequence<T>&), Sequence<T>* firstItems);
    LazySequence(T (*rule)(const Sequence<T>&), Sequence<T>* firstItems, int finiteLength);
    LazySequence(const LazySequence<T>& other);
    LazySequence<T>& operator=(const LazySequence<T>& other);
    ~LazySequence();

    T GetFirst();
    T GetLast();
    T Get(int index);
    LazySequence<T>* GetSubsequence(int startIndex, int endIndex);

    Cardinal GetLength() const;
    int GetMaterializedCount() const;

    LazySequence<T>* Append(T item);
    LazySequence<T>* Prepend(T item);
    LazySequence<T>* InsertAt(T item, int index);
    LazySequence<T>* Concat(LazySequence<T>* other);

    template<class R>
    LazySequence<R>* Map(R (*mapper)(T));

    LazySequence<T>* Where(bool (*predicate)(T), int scanLimit);

    template<class R>
    R Reduce(R (*reducer)(R, T), R initial, int scanLimit);
};

#include "LazySequence.tpp"
