#pragma once

#include "RunningMedian.h"

template<class T>
bool RunningMedian<T>::greaterThan(T left, T right) {
    return left > right;
}

template<class T>
bool RunningMedian<T>::lessThan(T left, T right) {
    return left < right;
}

template<class T>
RunningMedian<T>::RunningMedian(ReadOnlyStream<T>* inputStream)
    : stream(inputStream),
      lowerHalf(new BinaryHeap<T>(greaterThan)),
      upperHalf(new BinaryHeap<T>(lessThan)) {
    if (inputStream == nullptr)
        throw InvalidArgument("RunningMedian: stream is null");
}

template<class T>
RunningMedian<T>::~RunningMedian() {
    delete lowerHalf;
    delete upperHalf;
}

template<class T>
void RunningMedian<T>::rebalance() {
    if (lowerHalf->GetSize() > upperHalf->GetSize() + 1)
        upperHalf->Insert(lowerHalf->ExtractTop());
    else if (upperHalf->GetSize() > lowerHalf->GetSize())
        lowerHalf->Insert(upperHalf->ExtractTop());
}

template<class T>
void RunningMedian<T>::ProcessNext() {
    if (stream->IsEndOfStream())
        throw IndexOutOfRange("RunningMedian: end of stream");

    T item = stream->Read();
    if (lowerHalf->IsEmpty() || item <= lowerHalf->PeekTop())
        lowerHalf->Insert(item);
    else
        upperHalf->Insert(item);

    rebalance();
}

template<class T>
double RunningMedian<T>::GetMedian() const {
    if (lowerHalf->IsEmpty() && upperHalf->IsEmpty())
        throw InvalidArgument("RunningMedian: no processed items");
    if (lowerHalf->GetSize() > upperHalf->GetSize())
        return static_cast<double>(lowerHalf->PeekTop());
    return (static_cast<double>(lowerHalf->PeekTop()) +
            static_cast<double>(upperHalf->PeekTop())) / 2.0;
}

template<class T>
int RunningMedian<T>::GetCount() const {
    return lowerHalf->GetSize() + upperHalf->GetSize();
}
