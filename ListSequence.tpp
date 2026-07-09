#pragma once
#include "ListSequence.h"

template<class T>
Sequence<T>* ListSequence<T>::Append(T item) {
    ListSequence<T>* inst = static_cast<ListSequence<T>*>(this->Instance());
    inst->AppendInternal(item);
    return inst;
}

template<class T>
Sequence<T>* ListSequence<T>::Prepend(T item) {
    ListSequence<T>* inst = static_cast<ListSequence<T>*>(this->Instance());
    inst->PrependInternal(item);
    return inst;
}

template<class T>
Sequence<T>* ListSequence<T>::InsertAt(T item, int index) {
    ListSequence<T>* inst = static_cast<ListSequence<T>*>(this->Instance());
    inst->InsertAtInternal(item, index);
    return inst;
}

template<class T>
Sequence<T>* ListSequence<T>::EmptyClone() const {
    return new MutableListSequence<T>();
}

template<class T>
Sequence<T>* ListSequence<T>::GetSubsequence(int startIndex, int endIndex) const {
    LinkedList<T>* sub = this->list.GetSubList(startIndex, endIndex);
    auto* result = new MutableListSequence<T>(*sub);
    delete sub;
    return result;
}

template<class T>
Sequence<T>* ListSequence<T>::Concat(Sequence<T>* other) const {
    auto* result = static_cast<ListSequence<T>*>(this->Clone());
    for (int i = 0; i < other->GetLength(); i++)
        result->AppendInternal(other->Get(i));
    return result;
}
