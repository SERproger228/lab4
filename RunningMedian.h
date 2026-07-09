#pragma once

#include "BinaryHeap.h"
#include "Stream.h"

template<class T>
class RunningMedian {
private:
    ReadOnlyStream<T>* stream;
    BinaryHeap<T>* lowerHalf;
    BinaryHeap<T>* upperHalf;

    static bool greaterThan(T left, T right);
    static bool lessThan(T left, T right);
    void rebalance();

public:
    explicit RunningMedian(ReadOnlyStream<T>* inputStream);
    RunningMedian(const RunningMedian<T>& other) = delete;
    RunningMedian<T>& operator=(const RunningMedian<T>& other) = delete;
    ~RunningMedian();

    void ProcessNext();
    double GetMedian() const;
    int GetCount() const;
};

#include "RunningMedian.tpp"
