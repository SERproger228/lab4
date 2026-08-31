#pragma once
#include "Ordinal.h"

template<class T>
class IGenerator {
protected:
    int nextIndex;

public:
    IGenerator() : nextIndex(0) {}

    IGenerator(const IGenerator<T>& other) : nextIndex(other.nextIndex) {}

    virtual ~IGenerator() = default;

    virtual T Get(const Ordinal& index) const {
        (void)index;
        throw LogicError("Generator does not support direct ordinal indexing");
    }

    virtual T GetNext() = 0;
    virtual bool HasNext() const = 0;
    virtual IGenerator<T>* Clone() const = 0;
};
