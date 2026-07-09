#pragma once
#include "Sequence.h"
#include "LinkedList.h"

template<class T>
class ListSequence : public Sequence<T> {
protected:
    LinkedList<T> list;

    void AppendInternal(T item) override   { list.Append(item); }
    void PrependInternal(T item) override  { list.Prepend(item); }
    void InsertAtInternal(T item, int idx) override { list.InsertAt(item, idx); }

    Sequence<T>* EmptyClone() const override;

public:
    ListSequence() : list() {}
    ListSequence(T* data, int count) : list(data, count) {}
    explicit ListSequence(const LinkedList<T>& src) : list(src) {}
    ListSequence(const ListSequence<T>& other) : list(other.list) {}
    ~ListSequence() override = default;

    T GetFirst() const override { return list.GetFirst(); }
    T GetLast()  const override { return list.GetLast(); }
    T Get(int index) const override { return list.Get(index); }
    int GetLength() const override  { return list.GetLength(); }

    Sequence<T>* Append(T item) override;
    Sequence<T>* Prepend(T item) override;
    Sequence<T>* InsertAt(T item, int index) override;
    Sequence<T>* GetSubsequence(int startIndex, int endIndex) const override;
    Sequence<T>* Concat(Sequence<T>* other) const override;
};

template<class T>
class MutableListSequence : public ListSequence<T> {
protected:
    Sequence<T>* Instance() override { return this; }
    Sequence<T>* Clone() const override { return new MutableListSequence<T>(*this); }

public:
    MutableListSequence() : ListSequence<T>() {}
    MutableListSequence(T* data, int count) : ListSequence<T>(data, count) {}
    explicit MutableListSequence(const LinkedList<T>& src) : ListSequence<T>(src) {}
    MutableListSequence(const ListSequence<T>& other) : ListSequence<T>(other) {}
};

template<class T>
class ImmutableListSequence : public ListSequence<T> {
protected:
    Sequence<T>* Instance() override { return new ImmutableListSequence<T>(*this); }
    Sequence<T>* Clone() const override { return new ImmutableListSequence<T>(*this); }

public:
    ImmutableListSequence() : ListSequence<T>() {}
    ImmutableListSequence(T* data, int count) : ListSequence<T>(data, count) {}
    explicit ImmutableListSequence(const LinkedList<T>& src) : ListSequence<T>(src) {}
    ImmutableListSequence(const ListSequence<T>& other) : ListSequence<T>(other) {}
};

#include "ListSequence.tpp"
