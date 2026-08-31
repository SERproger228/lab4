#pragma once

template<class TFirst, class TSecond>
class Pair {
private:
    TFirst first;
    TSecond second;

public:
    Pair() : first(), second() {}
    Pair(const TFirst& first, const TSecond& second) : first(first), second(second) {}

    TFirst First() const { return first; }
    TSecond Second() const { return second; }

    bool operator==(const Pair<TFirst, TSecond>& other) const {
        return first == other.first && second == other.second;
    }
};
