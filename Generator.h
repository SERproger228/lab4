#pragma once

#include "ArraySequence.h"
#include "Cardinal.h"

template<class T>
class LazySequence;

template<class T>
class IGeneratorRule {
public:
    virtual ~IGeneratorRule() {}
    virtual T Generate(int index, Sequence<T>* materialized) = 0;
    virtual IGeneratorRule<T>* Clone() const = 0;
};

template<class T>
class RecurrentRule : public IGeneratorRule<T> {
private:
    T (*rule)(const Sequence<T>&);

public:
    explicit RecurrentRule(T (*rule)(const Sequence<T>&));
    T Generate(int index, Sequence<T>* materialized) override;
    IGeneratorRule<T>* Clone() const override;
};

template<class T>
class InsertAtRule : public IGeneratorRule<T> {
private:
    LazySequence<T>* source;
    T item;
    int index;

public:
    InsertAtRule(const LazySequence<T>& source, T item, int index);
    InsertAtRule(const InsertAtRule<T>& other);
    ~InsertAtRule() override;

    T Generate(int index, Sequence<T>* materialized) override;
    IGeneratorRule<T>* Clone() const override;
};

template<class T>
class ConcatRule : public IGeneratorRule<T> {
private:
    LazySequence<T>* left;
    LazySequence<T>* right;

public:
    ConcatRule(const LazySequence<T>& left, const LazySequence<T>& right);
    ConcatRule(const ConcatRule<T>& other);
    ~ConcatRule() override;

    T Generate(int index, Sequence<T>* materialized) override;
    IGeneratorRule<T>* Clone() const override;
};

template<class T, class R>
class MapRule : public IGeneratorRule<R> {
private:
    LazySequence<T>* source;
    R (*mapper)(T);

public:
    MapRule(const LazySequence<T>& source, R (*mapper)(T));
    MapRule(const MapRule<T, R>& other);
    ~MapRule() override;

    R Generate(int index, Sequence<R>* materialized) override;
    IGeneratorRule<R>* Clone() const override;
};

#include "Generator.tpp"
