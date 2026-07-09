#pragma once

#include "Generator.h"
#include "LazySequence.h"

template<class T>
RecurrentRule<T>::RecurrentRule(T (*rule)(const Sequence<T>&)) : rule(rule) {
    if (rule == nullptr)
        throw InvalidArgument("RecurrentRule: rule must not be null");
}

template<class T>
T RecurrentRule<T>::Generate(int, Sequence<T>* materialized) {
    if (materialized == nullptr)
        throw InvalidArgument("RecurrentRule: materialized sequence is null");
    return rule(*materialized);
}

template<class T>
IGeneratorRule<T>* RecurrentRule<T>::Clone() const {
    return new RecurrentRule<T>(rule);
}

template<class T>
InsertAtRule<T>::InsertAtRule(const LazySequence<T>& source, T item, int index)
    : source(new LazySequence<T>(source)), item(item), index(index) {}

template<class T>
InsertAtRule<T>::InsertAtRule(const InsertAtRule<T>& other)
    : source(new LazySequence<T>(*other.source)), item(other.item), index(other.index) {}

template<class T>
InsertAtRule<T>::~InsertAtRule() {
    delete source;
}

template<class T>
T InsertAtRule<T>::Generate(int targetIndex, Sequence<T>*) {
    if (targetIndex < index)
        return source->Get(targetIndex);
    if (targetIndex == index)
        return item;
    return source->Get(targetIndex - 1);
}

template<class T>
IGeneratorRule<T>* InsertAtRule<T>::Clone() const {
    return new InsertAtRule<T>(*this);
}

template<class T>
ConcatRule<T>::ConcatRule(const LazySequence<T>& left, const LazySequence<T>& right)
    : left(new LazySequence<T>(left)), right(new LazySequence<T>(right)) {}

template<class T>
ConcatRule<T>::ConcatRule(const ConcatRule<T>& other)
    : left(new LazySequence<T>(*other.left)), right(new LazySequence<T>(*other.right)) {}

template<class T>
ConcatRule<T>::~ConcatRule() {
    delete left;
    delete right;
}

template<class T>
T ConcatRule<T>::Generate(int index, Sequence<T>*) {
    if (left->GetLength().IsInfinite())
        return left->Get(index);
    int leftLength = left->GetLength().Value();
    if (index < leftLength)
        return left->Get(index);
    return right->Get(index - leftLength);
}

template<class T>
IGeneratorRule<T>* ConcatRule<T>::Clone() const {
    return new ConcatRule<T>(*this);
}

template<class T, class R>
MapRule<T, R>::MapRule(const LazySequence<T>& source, R (*mapper)(T))
    : source(new LazySequence<T>(source)), mapper(mapper) {
    if (mapper == nullptr)
        throw InvalidArgument("MapRule: mapper must not be null");
}

template<class T, class R>
MapRule<T, R>::MapRule(const MapRule<T, R>& other)
    : source(new LazySequence<T>(*other.source)), mapper(other.mapper) {}

template<class T, class R>
MapRule<T, R>::~MapRule() {
    delete source;
}

template<class T, class R>
R MapRule<T, R>::Generate(int index, Sequence<R>*) {
    return mapper(source->Get(index));
}

template<class T, class R>
IGeneratorRule<R>* MapRule<T, R>::Clone() const {
    return new MapRule<T, R>(*this);
}
