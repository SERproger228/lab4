#pragma once
#include "ArraySequence.h"
#include "IGenerator.h"
#include "Ordinal.h"
#include "Pair.h"

template<class T>
static MutableArraySequence<T>* CopyToMutableArray(
    const Sequence<T>* source
) {
    auto* copy = new MutableArraySequence<T>();

    try {
        if (!source) {
            return copy;
        }

        for (int i = 0; i < source->GetLength(); i++) {
            copy->Append(source->Get(i));
        }

        return copy;
    } catch (...) {
        delete copy;
        throw;
    }
}

template<class T>
class SequenceGenerator : public IGenerator<T> {
private:
    MutableArraySequence<T>* source;

public:
    explicit SequenceGenerator(const Sequence<T>* source)
        : IGenerator<T>(), source(nullptr) {
        if (!source) {
            throw InvalidArgument("SequenceGenerator source is null");
        }
        this->source = CopyToMutableArray(source);
    }

    SequenceGenerator(const SequenceGenerator<T>& other)
        : IGenerator<T>(other), source(CopyToMutableArray(other.source)) {}

    ~SequenceGenerator() override {
        delete source;
    }

    T GetNext() override {
        if (!HasNext()) {
            throw IndexOutOfRange("SequenceGenerator is exhausted");
        }
        T result = source->Get(this->nextIndex);
        this->nextIndex++;
        return result;
    }

    bool HasNext() const override {
        return this->nextIndex < source->GetLength();
    }

    IGenerator<T>* Clone() const override {
        return new SequenceGenerator<T>(*this);
    }
};

template<class T>
class ArithmeticGenerator : public IGenerator<T> {
private:
    T current;
    T step;
    bool finite;
    int limit;

public:
    ArithmeticGenerator(T start, T step, Ordinal length = Ordinal::Omega())
        : IGenerator<T>(),
          current(start),
          step(step),
          finite(length.IsFinite()),
          limit(length.IsFinite() ? length.GetFinite() : 0) {
    }

    ArithmeticGenerator(const ArithmeticGenerator<T>& other)
        : IGenerator<T>(other),
          current(other.current),
          step(other.step),
          finite(other.finite),
          limit(other.limit) {}

    T GetNext() override {
        if (!HasNext()) {
            throw IndexOutOfRange("ArithmeticGenerator is exhausted");
        }
        T result = current;
        current = current + step;
        this->nextIndex++;
        return result;
    }

    bool HasNext() const override {
        return !finite || this->nextIndex < limit;
    }

    IGenerator<T>* Clone() const override {
        return new ArithmeticGenerator<T>(*this);
    }
};

template<class T>
class RecurrentGenerator : public IGenerator<T> {
public:
    typedef T (*RuleFunc)(const Sequence<T>* previous);

private:
    RuleFunc rule;
    MutableArraySequence<T>* history;
    bool finite;
    int limit;

public:
    RecurrentGenerator(RuleFunc rule, const Sequence<T>* seed,
                       Ordinal length = Ordinal::Omega())
        : IGenerator<T>(),
          rule(rule),
          history(nullptr),
          finite(length.IsFinite()),
          limit(length.IsFinite() ? length.GetFinite() : 0) {
        if (!rule) {
            throw InvalidArgument("RecurrentGenerator rule is null");
        }
        if (!seed) {
            throw InvalidArgument("RecurrentGenerator seed is null");
        }
        history = CopyToMutableArray(seed);
    }

    RecurrentGenerator(const RecurrentGenerator<T>& other)
        : IGenerator<T>(other),
          rule(other.rule),
          history(CopyToMutableArray(other.history)),
          finite(other.finite),
          limit(other.limit) {}

    ~RecurrentGenerator() override {
        delete history;
    }

    T GetNext() override {
        if (!HasNext()) {
            throw IndexOutOfRange("RecurrentGenerator is exhausted");
        }
        T result;
        if (this->nextIndex < history->GetLength()) {
            result = history->Get(this->nextIndex);
        } else {
            history->Append(rule(history));
            result = history->GetLast();
        }
        this->nextIndex++;
        return result;
    }

    bool HasNext() const override {
        return !finite || this->nextIndex < limit;
    }

    IGenerator<T>* Clone() const override {
        return new RecurrentGenerator<T>(*this);
    }
};
