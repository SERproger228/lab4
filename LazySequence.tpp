#pragma once

#include "LazySequence.h"

template<class T>
LazySequence<T>::LazySequence()
    : materialized(new MutableArraySequence<T>()), rule(nullptr), length(Cardinal(0)) {}

template<class T>
LazySequence<T>::LazySequence(T* items, int count)
    : materialized(new MutableArraySequence<T>(items, count)), rule(nullptr), length(Cardinal(count)) {
    if (count < 0)
        throw InvalidArgument("LazySequence: count cannot be negative");
}

template<class T>
LazySequence<T>::LazySequence(Sequence<T>* seq)
    : materialized(new MutableArraySequence<T>()), rule(nullptr), length(Cardinal(0)) {
    if (seq == nullptr)
        throw InvalidArgument("LazySequence: source sequence is null");
    length = Cardinal(seq->GetLength());
    for (int i = 0; i < seq->GetLength(); i++)
        materialized->Append(seq->Get(i));
}

template<class T>
LazySequence<T>::LazySequence(T (*rule)(const Sequence<T>&), Sequence<T>* firstItems)
    : materialized(new MutableArraySequence<T>()), rule(nullptr), length(Cardinal::Infinity()) {
    if (rule == nullptr || firstItems == nullptr)
        throw InvalidArgument("LazySequence: rule and first items must not be null");
    this->rule = new RecurrentRule<T>(rule);
    for (int i = 0; i < firstItems->GetLength(); i++)
        materialized->Append(firstItems->Get(i));
}

template<class T>
LazySequence<T>::LazySequence(T (*rule)(const Sequence<T>&), Sequence<T>* firstItems, int finiteLength)
    : materialized(new MutableArraySequence<T>()), rule(nullptr), length(Cardinal(finiteLength)) {
    if (finiteLength < 0)
        throw InvalidArgument("LazySequence: finite length cannot be negative");
    if (rule == nullptr || firstItems == nullptr)
        throw InvalidArgument("LazySequence: rule and first items must not be null");
    if (firstItems->GetLength() > finiteLength)
        throw InvalidArgument("LazySequence: seed count cannot exceed finite length");
    this->rule = new RecurrentRule<T>(rule);
    for (int i = 0; i < firstItems->GetLength(); i++)
        materialized->Append(firstItems->Get(i));
}

template<class T>
LazySequence<T>::LazySequence(IGeneratorRule<T>* rule, Cardinal length)
    : materialized(new MutableArraySequence<T>()), rule(rule), length(length) {
    if (rule == nullptr)
        throw InvalidArgument("LazySequence: generator rule is null");
}

template<class T>
LazySequence<T>::LazySequence(const LazySequence<T>& other)
    : materialized(new MutableArraySequence<T>()),
      rule(other.rule == nullptr ? nullptr : other.rule->Clone()),
      length(other.length) {
    for (int i = 0; i < other.materialized->GetLength(); i++)
        materialized->Append(other.materialized->Get(i));
}

template<class T>
LazySequence<T>& LazySequence<T>::operator=(const LazySequence<T>& other) {
    if (this == &other) return *this;
    Sequence<T>* materializedCopy = new MutableArraySequence<T>();
    for (int i = 0; i < other.materialized->GetLength(); i++)
        materializedCopy->Append(other.materialized->Get(i));
    IGeneratorRule<T>* ruleCopy = other.rule == nullptr ? nullptr : other.rule->Clone();
    delete materialized;
    delete rule;
    materialized = materializedCopy;
    rule = ruleCopy;
    length = other.length;
    return *this;
}

template<class T>
LazySequence<T>::~LazySequence() {
    delete materialized;
    delete rule;
}

template<class T>
void LazySequence<T>::materializeTo(int index) {
    if (index < 0)
        throw IndexOutOfRange("LazySequence: negative index");
    if (length.IsFinite() && index >= length.Value())
        throw IndexOutOfRange("LazySequence: index out of range");
    if (rule == nullptr && index >= materialized->GetLength())
        throw IndexOutOfRange("LazySequence: index out of range");
    while (materialized->GetLength() <= index) {
        materialized->Append(rule->Generate(materialized->GetLength(), materialized));
    }
}

template<class T>
Sequence<T>* LazySequence<T>::materializeAllFinite() {
    if (length.IsInfinite())
        throw InvalidArgument("LazySequence: cannot materialize infinite sequence");
    if (length.Value() > 0)
        materializeTo(length.Value() - 1);
    Sequence<T>* result = new MutableArraySequence<T>();
    for (int i = 0; i < materialized->GetLength(); i++)
        result->Append(materialized->Get(i));
    return result;
}

template<class T>
T LazySequence<T>::GetFirst() {
    return Get(0);
}

template<class T>
T LazySequence<T>::GetLast() {
    if (length.IsInfinite())
        throw InvalidArgument("LazySequence: infinite sequence has no last item");
    if (length.Value() == 0)
        throw IndexOutOfRange("LazySequence: sequence is empty");
    return Get(length.Value() - 1);
}

template<class T>
T LazySequence<T>::Get(int index) {
    materializeTo(index);
    return materialized->Get(index);
}

template<class T>
LazySequence<T>* LazySequence<T>::GetSubsequence(int startIndex, int endIndex) {
    if (startIndex < 0 || endIndex < 0 || startIndex > endIndex)
        throw IndexOutOfRange("LazySequence: subsequence indices out of range");
    materializeTo(endIndex);
    Sequence<T>* result = new MutableArraySequence<T>();
    for (int i = startIndex; i <= endIndex; i++)
        result->Append(materialized->Get(i));
    LazySequence<T>* lazy = new LazySequence<T>(result);
    delete result;
    return lazy;
}

template<class T>
Cardinal LazySequence<T>::GetLength() const {
    return length;
}

template<class T>
int LazySequence<T>::GetMaterializedCount() const {
    return materialized->GetLength();
}

template<class T>
LazySequence<T>* LazySequence<T>::Append(T item) {
    if (length.IsInfinite()) {
        LazySequence<T> tail(&item, 1);
        return Concat(&tail);
    }
    return InsertAt(item, length.Value());
}

template<class T>
LazySequence<T>* LazySequence<T>::Prepend(T item) {
    return InsertAt(item, 0);
}

template<class T>
LazySequence<T>* LazySequence<T>::InsertAt(T item, int index) {
    if (index < 0)
        throw IndexOutOfRange("LazySequence: insert index out of range");
    if (length.IsFinite() && index > length.Value())
        throw IndexOutOfRange("LazySequence: insert index out of range");
    Cardinal newLength = length.IsInfinite() ? Cardinal::Infinity() : Cardinal(length.Value() + 1);
    return new LazySequence<T>(new InsertAtRule<T>(*this, item, index), newLength);
}

template<class T>
LazySequence<T>* LazySequence<T>::Concat(LazySequence<T>* other) {
    if (other == nullptr)
        throw InvalidArgument("LazySequence: other sequence is null");
    Cardinal newLength = length.IsInfinite() || other->GetLength().IsInfinite()
        ? Cardinal::Infinity()
        : Cardinal(length.Value() + other->GetLength().Value());
    return new LazySequence<T>(new ConcatRule<T>(*this, *other), newLength);
}

template<class T>
template<class R>
LazySequence<R>* LazySequence<T>::Map(R (*mapper)(T)) {
    if (mapper == nullptr)
        throw InvalidArgument("LazySequence: mapper is null");
    return new LazySequence<R>(new MapRule<T, R>(*this, mapper), length);
}

template<class T>
LazySequence<T>* LazySequence<T>::Where(bool (*predicate)(T), int scanLimit) {
    if (predicate == nullptr)
        throw InvalidArgument("LazySequence: predicate is null");
    if (scanLimit < 0)
        throw InvalidArgument("LazySequence: scan limit cannot be negative");
    int limit = scanLimit;
    if (length.IsFinite() && length.Value() < limit)
        limit = length.Value();
    Sequence<T>* result = new MutableArraySequence<T>();
    for (int i = 0; i < limit; i++) {
        T item = Get(i);
        if (predicate(item))
            result->Append(item);
    }
    LazySequence<T>* lazy = new LazySequence<T>(result);
    delete result;
    return lazy;
}

template<class T>
template<class R>
R LazySequence<T>::Reduce(R (*reducer)(R, T), R initial, int scanLimit) {
    if (reducer == nullptr)
        throw InvalidArgument("LazySequence: reducer is null");
    if (scanLimit < 0)
        throw InvalidArgument("LazySequence: scan limit cannot be negative");
    int limit = scanLimit;
    if (length.IsFinite() && length.Value() < limit)
        limit = length.Value();
    R result = initial;
    for (int i = 0; i < limit; i++)
        result = reducer(result, Get(i));
    return result;
}
