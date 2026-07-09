#pragma once

#include "Stream.h"

template<class T>
struct Stats {
    int count;
    T sum;
    T min;
    T max;
    double mean;

    Stats() : count(0), sum(T()), min(T()), max(T()), mean(0.0) {}
};

template<class T>
class OnlineStatsCollector {
private:
    Stats<T> stats;

public:
    void Add(T item);
    Stats<T> Process(ReadOnlyStream<T>& stream, int limit);
    Stats<T> GetStats() const;
};

#include "OnlineStats.tpp"
