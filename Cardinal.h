#pragma once

#include "exceptions.h"

class Cardinal {
private:
    bool infinite;
    int value;

public:
    Cardinal() : infinite(false), value(0) {}
    explicit Cardinal(int value) : infinite(false), value(value) {
        if (value < 0)
            throw InvalidArgument("Cardinal cannot be negative");
    }

    static Cardinal Infinity() {
        Cardinal result;
        result.infinite = true;
        return result;
    }

    bool IsInfinite() const { return infinite; }
    bool IsFinite() const { return !infinite; }

    int Value() const {
        if (infinite)
            throw InvalidArgument("Infinite cardinal has no finite value");
        return value;
    }
};
