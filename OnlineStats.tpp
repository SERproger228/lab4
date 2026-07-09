#pragma once

#include "OnlineStats.h"

template<class T>
void OnlineStatsCollector<T>::Add(T item) {
    if (stats.count == 0) {
        stats.min = item;
        stats.max = item;
        stats.sum = item;
    } else {
        if (item < stats.min) stats.min = item;
        if (item > stats.max) stats.max = item;
        stats.sum = stats.sum + item;
    }
    stats.count += 1;
    stats.mean = static_cast<double>(stats.sum) / stats.count;
}

template<class T>
Stats<T> OnlineStatsCollector<T>::Process(ReadOnlyStream<T>& stream, int limit) {
    if (limit < 0)
        throw InvalidArgument("OnlineStatsCollector: limit cannot be negative");
    int processed = 0;
    while (processed < limit && !stream.IsEndOfStream()) {
        Add(stream.Read());
        processed += 1;
    }
    return stats;
}

template<class T>
Stats<T> OnlineStatsCollector<T>::GetStats() const {
    return stats;
}
