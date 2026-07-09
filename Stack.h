#pragma once
#include "Sequence.h"
#include "ArraySequence.h"
#include "ListSequence.h"
#include "IEnumerable.h"
#include "exceptions.h"

template<class T>
class Stack : public IEnumerable<T> {
public:
    enum class Backing { Array, List };

private:
    Sequence<T>* items;
    Backing backing;

    Sequence<T>* makeEmpty() const;

    Stack(Sequence<T>* seq, Backing b) : items(seq), backing(b) {}

public:
    explicit Stack(Backing backing = Backing::List);
    Stack(T* data, int count, Backing backing = Backing::List);
    Stack(const Stack<T>& other);
    Stack<T>& operator=(const Stack<T>& other);
    ~Stack();

    void Push(T item);
    T Pop();
    T Top() const;
    bool IsEmpty() const;
    int GetLength() const;
    T Get(int index) const;

    Stack<T>* Map(T (*f)(T)) const;
    Stack<T>* Where(bool (*f)(T)) const;
    T Reduce(T (*f)(T, T), T initial) const;
    Stack<T>* Concat(const Stack<T>& other) const;
    Stack<T>* GetSubsequence(int startIndex, int endIndex) const;
    bool ContainsSubsequence(const Stack<T>& sub) const;

    Stack<T> operator+(const Stack<T>& other) const;
    bool operator==(const Stack<T>& other) const;
    bool operator!=(const Stack<T>& other) const { return !(*this == other); }
    T operator[](int index) const { return Get(index); }

    class StackEnumerator : public IEnumerator<T> {
        const Stack<T>* owner;
        int index;
    public:
        explicit StackEnumerator(const Stack<T>* s) : owner(s), index(-1) {}
        bool MoveNext() override { index++; return index < owner->GetLength(); }
        T Current() const override { return owner->Get(index); }
        void Reset() override { index = -1; }
    };

    IEnumerator<T>* GetEnumerator() const override { return new StackEnumerator(this); }
};

#include "Stack.tpp"
