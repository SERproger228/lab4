#pragma once
#include "Generators.h"

template<class T>
class LazySequence {
private:
    mutable MutableArraySequence<T>* materialized;
    mutable IGenerator<T>* generator;
    mutable Ordinal length;

    void AppendMaterialized(const T& item) const;
    void MaterializeTo(int index) const;
    static Ordinal MinLength(const Ordinal& first, const Ordinal& second);

public:
    LazySequence();
    LazySequence(T* items, int count);
    explicit LazySequence(Sequence<T>* source);
    LazySequence(IGenerator<T>* generator, Ordinal length);
    LazySequence(T (*rule)(const Sequence<T>*), Sequence<T>* seed, Ordinal length = Ordinal::Omega());
    LazySequence(const LazySequence<T>& other);
    LazySequence<T>& operator=(const LazySequence<T>& other);
    ~LazySequence();

    T GetFirst() const;
    T GetLast() const;
    T Get(int index) const;
    T Get(const Ordinal& index) const;
    LazySequence<T>* GetSubsequence(int startIndex, int endIndex) const;
    int GetLength() const;

    Ordinal GetOrdinalLength() const;
    bool HasFiniteLength() const;
    int GetMaterializedCount() const;

    LazySequence<T>* Append(T item);
    LazySequence<T>* Prepend(T item);
    LazySequence<T>* InsertAt(T item, int index);
    LazySequence<T>* Concat(Sequence<T>* other) const;
    LazySequence<T>* Concat(const LazySequence<T>* other) const;
    LazySequence<T>* Take(int count) const;
    LazySequence<T>* Skip(int count) const;
    LazySequence<T>* Where(bool (*predicate)(T)) const;

    template<class U>
    LazySequence<U>* Map(U (*mapper)(T)) const;

    template<class U>
    LazySequence<Pair<T, U>>* Zip(const LazySequence<U>* other) const;

    template<class U>
    U Reduce(U (*reducer)(U, T), U initial) const;
};

#include "LazySequence.tpp"
