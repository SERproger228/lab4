#pragma once
#include "LazySequence.h"
#include "OrdinalIndexing.h"

template<class T>
class TakeGenerator : public IGenerator<T> {
private:
    LazySequence<T> source;
    int limit;

public:
    TakeGenerator(const LazySequence<T>& source, int limit)
        : IGenerator<T>(), source(source), limit(limit) {
        if (limit < 0) {
            throw InvalidArgument("TakeGenerator count cannot be negative");
        }
    }

    TakeGenerator(const TakeGenerator<T>& other)
        : IGenerator<T>(other), source(other.source), limit(other.limit) {}

    T GetNext() override {
        if (!HasNext()) {
            throw IndexOutOfRange("TakeGenerator is exhausted");
        }
        T result = source.Get(this->nextIndex);
        this->nextIndex++;
        return result;
    }

    bool HasNext() const override {
        if (this->nextIndex >= limit) {
            return false;
        }
        if (source.HasFiniteLength()) {
            return this->nextIndex < source.GetLength();
        }
        return true;
    }

    IGenerator<T>* Clone() const override {
        return new TakeGenerator<T>(*this);
    }
};

template<class T>
class SkipGenerator : public IGenerator<T> {
private:
    LazySequence<T> source;
    int count;

public:
    SkipGenerator(const LazySequence<T>& source, int count)
        : IGenerator<T>(), source(source), count(count) {
        if (count < 0) {
            throw InvalidArgument("SkipGenerator count cannot be negative");
        }
    }

    SkipGenerator(const SkipGenerator<T>& other)
        : IGenerator<T>(other), source(other.source), count(other.count) {}

    T Get(const Ordinal& index) const override {
        if (!index.IsFinite()) {
            return source.Get(index);
        }
        throw LogicError("SkipGenerator does not support finite ordinal direct indexing");
    }

    T GetNext() override {
        if (!HasNext()) {
            throw IndexOutOfRange("SkipGenerator is exhausted");
        }
        T result = source.Get(this->nextIndex + count);
        this->nextIndex++;
        return result;
    }

    bool HasNext() const override {
        if (!source.HasFiniteLength()) {
            return true;
        }
        return this->nextIndex + count < source.GetLength();
    }

    IGenerator<T>* Clone() const override {
        return new SkipGenerator<T>(*this);
    }
};

template<class SourceT, class TargetT>
class MapGenerator : public IGenerator<TargetT> {
public:
    typedef TargetT (*Mapper)(SourceT item);

private:
    LazySequence<SourceT> source;
    Mapper mapper;

public:
    MapGenerator(const LazySequence<SourceT>& source, Mapper mapper)
        : IGenerator<TargetT>(), source(source), mapper(mapper) {
        if (!mapper) {
            throw InvalidArgument("MapGenerator mapper is null");
        }
    }

    MapGenerator(const MapGenerator<SourceT, TargetT>& other)
        : IGenerator<TargetT>(other), source(other.source), mapper(other.mapper) {}

    TargetT Get(const Ordinal& index) const override {
        if (!index.IsFinite()) {
            return mapper(source.Get(index));
        }
        throw LogicError("MapGenerator does not support finite ordinal direct indexing");
    }

    TargetT GetNext() override {
        if (!HasNext()) {
            throw IndexOutOfRange("MapGenerator is exhausted");
        }
        SourceT item = source.Get(this->nextIndex);
        TargetT mapped = mapper(item);
        this->nextIndex++;
        return mapped;
    }

    bool HasNext() const override {
        return !source.HasFiniteLength()
            || this->nextIndex < source.GetLength();
    }

    IGenerator<TargetT>* Clone() const override {
        return new MapGenerator<SourceT, TargetT>(*this);
    }
};

template<class T>
class PrependGenerator : public IGenerator<T> {
private:
    LazySequence<T> source;
    T item;

public:
    PrependGenerator(const LazySequence<T>& source, const T& item)
        : IGenerator<T>(), source(source), item(item) {}

    PrependGenerator(const PrependGenerator<T>& other)
        : IGenerator<T>(other), source(other.source), item(other.item) {}

    T Get(const Ordinal& index) const override {
        if (!index.IsFinite()) {
            return source.Get(index);
        }
        throw LogicError("PrependGenerator does not support finite ordinal direct indexing");
    }

    T GetNext() override {
        if (!HasNext()) {
            throw IndexOutOfRange("PrependGenerator is exhausted");
        }
        T result = this->nextIndex == 0
            ? item
            : source.Get(this->nextIndex - 1);
        this->nextIndex++;
        return result;
    }

    bool HasNext() const override {
        if (!source.HasFiniteLength()) {
            return true;
        }
        return this->nextIndex <= source.GetLength();
    }

    IGenerator<T>* Clone() const override {
        return new PrependGenerator<T>(*this);
    }
};

template<class T>
class AppendGenerator : public IGenerator<T> {
private:
    LazySequence<T> source;
    T item;

public:
    AppendGenerator(const LazySequence<T>& source, const T& item)
        : IGenerator<T>(), source(source), item(item) {}

    AppendGenerator(const AppendGenerator<T>& other)
        : IGenerator<T>(other), source(other.source), item(other.item) {}

    T Get(const Ordinal& index) const override {
        if (index.IsFinite()) {
            throw LogicError("AppendGenerator does not support finite ordinal direct indexing");
        }
        Ordinal sourceLength = source.GetOrdinalLength();
        if (OrdinalIndexing::IsElementIndexInsideLength(index, sourceLength)) {
            return source.Get(index);
        }
        if (!sourceLength.IsFinite()
            && index == (sourceLength + Ordinal::Number(1))) {
            return item;
        }
        throw IndexOutOfRange("AppendGenerator ordinal index is out of range");
    }

    T GetNext() override {
        if (!HasNext()) {
            throw IndexOutOfRange("AppendGenerator is exhausted");
        }
        if (!source.HasFiniteLength()) {
            T result = source.Get(this->nextIndex);
            this->nextIndex++;
            return result;
        }
        int sourceLength = source.GetLength();
        T result = this->nextIndex < sourceLength
            ? source.Get(this->nextIndex)
            : item;
        this->nextIndex++;
        return result;
    }

    bool HasNext() const override {
        if (!source.HasFiniteLength()) {
            return true;
        }
        return this->nextIndex <= source.GetLength();
    }

    IGenerator<T>* Clone() const override {
        return new AppendGenerator<T>(*this);
    }
};

template<class T>
class InsertGenerator : public IGenerator<T> {
private:
    LazySequence<T> source;
    T item;
    int insertIndex;

public:
    InsertGenerator(const LazySequence<T>& source, const T& item, int insertIndex)
        : IGenerator<T>(),
          source(source),
          item(item),
          insertIndex(insertIndex) {
        if (insertIndex < 0) {
            throw IndexOutOfRange("InsertGenerator index is negative");
        }
    }

    InsertGenerator(const InsertGenerator<T>& other)
        : IGenerator<T>(other),
          source(other.source),
          item(other.item),
          insertIndex(other.insertIndex) {}

    T Get(const Ordinal& index) const override {
        if (!index.IsFinite()) {
            return source.Get(index);
        }
        throw LogicError("InsertGenerator does not support finite ordinal direct indexing");
    }

    T GetNext() override {
        if (!HasNext()) {
            throw IndexOutOfRange("InsertGenerator is exhausted");
        }
        T result;
        if (this->nextIndex < insertIndex) {
            result = source.Get(this->nextIndex);
        } else if (this->nextIndex == insertIndex) {
            result = item;
        } else {
            result = source.Get(this->nextIndex - 1);
        }
        this->nextIndex++;
        return result;
    }

    bool HasNext() const override {
        if (!source.HasFiniteLength()) {
            return true;
        }
        return this->nextIndex <= source.GetLength();
    }

    IGenerator<T>* Clone() const override {
        return new InsertGenerator<T>(*this);
    }
};

template<class T>
class ConcatGenerator : public IGenerator<T> {
private:
    LazySequence<T> first;
    LazySequence<T> second;

public:
    ConcatGenerator(const LazySequence<T>& first, const LazySequence<T>& second)
        : IGenerator<T>(), first(first), second(second) {}

    ConcatGenerator(const ConcatGenerator<T>& other)
        : IGenerator<T>(other), first(other.first), second(other.second) {}

    T GetNext() override {
        if (!HasNext()) {
            throw IndexOutOfRange("ConcatGenerator is exhausted");
        }
        T result;
        if (!first.HasFiniteLength()) {
            result = first.Get(this->nextIndex);
        } else {
            int firstLength = first.GetLength();
            if (this->nextIndex < firstLength) {
                result = first.Get(this->nextIndex);
            } else {
                result = second.Get(this->nextIndex - firstLength);
            }
        }
        this->nextIndex++;
        return result;
    }

    bool HasNext() const override {
        if (!first.HasFiniteLength()) {
            return true;
        }
        int firstLength = first.GetLength();
        if (this->nextIndex < firstLength) {
            return true;
        }
        if (!second.HasFiniteLength()) {
            return true;
        }
        return this->nextIndex - firstLength < second.GetLength();
    }

    T Get(const Ordinal& index) const override {
        if (index.IsFinite()) {
            throw LogicError("ConcatGenerator does not support finite ordinal direct indexing");
        }
        Ordinal firstLength = first.GetOrdinalLength();
        if (OrdinalIndexing::IsElementIndexInsideLength(index, firstLength)) {
            return first.Get(index);
        }
        Ordinal local;
        if (OrdinalIndexing::TryTranslateAfterPrefix(firstLength, index, local)) {
            return second.Get(local);
        }
        throw IndexOutOfRange("ConcatGenerator ordinal index is out of range");
    }

    IGenerator<T>* Clone() const override {
        return new ConcatGenerator<T>(*this);
    }
};

template<class TFirst, class TSecond>
class ZipGenerator : public IGenerator<Pair<TFirst, TSecond>> {
private:
    LazySequence<TFirst> first;
    LazySequence<TSecond> second;

public:
    ZipGenerator(const LazySequence<TFirst>& first,
                 const LazySequence<TSecond>& second)
        : IGenerator<Pair<TFirst, TSecond>>(), first(first), second(second) {}

    ZipGenerator(const ZipGenerator<TFirst, TSecond>& other)
        : IGenerator<Pair<TFirst, TSecond>>(other),
          first(other.first),
          second(other.second) {}

    Pair<TFirst, TSecond> Get(const Ordinal& index) const override {
        if (!index.IsFinite()) {
            return Pair<TFirst, TSecond>(first.Get(index), second.Get(index));
        }
        throw LogicError("ZipGenerator does not support finite ordinal direct indexing");
    }

    Pair<TFirst, TSecond> GetNext() override {
        if (!HasNext()) {
            throw IndexOutOfRange("ZipGenerator is exhausted");
        }
        TFirst firstItem = first.Get(this->nextIndex);
        TSecond secondItem = second.Get(this->nextIndex);
        this->nextIndex++;
        return Pair<TFirst, TSecond>(firstItem, secondItem);
    }

    bool HasNext() const override {
        bool firstHas = !first.HasFiniteLength()
            || this->nextIndex < first.GetLength();
        bool secondHas = !second.HasFiniteLength()
            || this->nextIndex < second.GetLength();
        return firstHas && secondHas;
    }

    IGenerator<Pair<TFirst, TSecond>>* Clone() const override {
        return new ZipGenerator<TFirst, TSecond>(*this);
    }
};

template<class T>
void LazySequence<T>::AppendMaterialized(const T& item) const {
    materialized->Append(item);
}

template<class T>
void LazySequence<T>::MaterializeTo(int index) const {
    if (index < 0) {
        throw IndexOutOfRange("LazySequence::Get negative index");
    }
    if (length.IsFinite() && index >= length.GetFinite()) {
        throw IndexOutOfRange("LazySequence::Get index is out of finite range");
    }
    while (materialized->GetLength() <= index) {
        if (!generator) {
            throw IndexOutOfRange("LazySequence has no generator for requested index");
        }
        AppendMaterialized(generator->GetNext());
    }
}

template<class T>
Ordinal LazySequence<T>::MinLength(const Ordinal& first, const Ordinal& second) {
    return first < second ? first : second;
}

template<class T>
LazySequence<T>::LazySequence()
    : materialized(new MutableArraySequence<T>()),
      generator(nullptr),
      length(Ordinal::Zero()) {}

template<class T>
LazySequence<T>::LazySequence(T* items, int count)
    : materialized(nullptr),
      generator(nullptr),
      length(Ordinal::Zero()) {
    if (count < 0) {
        throw InvalidArgument("LazySequence item count is negative");
    }
    materialized = new MutableArraySequence<T>(items, count);
    length = Ordinal::Number(count);
}

template<class T>
LazySequence<T>::LazySequence(Sequence<T>* source)
    : materialized(nullptr),
      generator(nullptr),
      length(Ordinal::Zero()) {
    if (!source) {
        throw InvalidArgument("LazySequence source sequence is null");
    }
    materialized = CopyToMutableArray(source);
    length = Ordinal::Number(source->GetLength());
}

template<class T>
LazySequence<T>::LazySequence(IGenerator<T>* generator, Ordinal length)
    : materialized(nullptr),
      generator(nullptr),
      length(length) {
    if (!generator) {
        throw InvalidArgument("LazySequence generator is null");
    }
    try {
        materialized = new MutableArraySequence<T>();
        this->generator = generator;
    } catch (...) {
        delete generator;
        delete materialized;
        materialized = nullptr;
        throw;
    }
}

template<class T>
LazySequence<T>::LazySequence(T (*rule)(const Sequence<T>*), Sequence<T>* seed, Ordinal length)
    : materialized(nullptr),
      generator(nullptr),
      length(length) {
    if (!rule) {
        throw InvalidArgument("LazySequence recurrent rule is null");
    }
    if (!seed) {
        throw InvalidArgument("LazySequence recurrent seed is null");
    }
    MutableArraySequence<T>* newMaterialized = nullptr;
    IGenerator<T>* newGenerator = nullptr;
    try {
        newMaterialized = new MutableArraySequence<T>();
        newGenerator = new RecurrentGenerator<T>(rule, seed, length);
    } catch (...) {
        delete newMaterialized;
        delete newGenerator;
        throw;
    }
    materialized = newMaterialized;
    generator = newGenerator;
}

template<class T>
LazySequence<T>::LazySequence(const LazySequence<T>& other)
    : materialized(nullptr),
      generator(nullptr),
      length(other.length) {
    MutableArraySequence<T>* materializedCopy = CopyToMutableArray(other.materialized);
    IGenerator<T>* generatorCopy = nullptr;
    try {
        generatorCopy = other.generator ? other.generator->Clone() : nullptr;
    } catch (...) {
        delete materializedCopy;
        delete generatorCopy;
        throw;
    }
    materialized = materializedCopy;
    generator = generatorCopy;
}

template<class T>
LazySequence<T>& LazySequence<T>::operator=(const LazySequence<T>& other) {
    if (this == &other) {
        return *this;
    }
    MutableArraySequence<T>* materializedCopy = CopyToMutableArray(other.materialized);
    IGenerator<T>* generatorCopy = nullptr;
    try {
        generatorCopy = other.generator ? other.generator->Clone() : nullptr;
    } catch (...) {
        delete materializedCopy;
        delete generatorCopy;
        throw;
    }
    delete materialized;
    delete generator;
    materialized = materializedCopy;
    generator = generatorCopy;
    length = other.length;
    return *this;
}

template<class T>
LazySequence<T>::~LazySequence() {
    delete materialized;
    delete generator;
}

template<class T>
T LazySequence<T>::GetFirst() const {
    return Get(0);
}

template<class T>
T LazySequence<T>::GetLast() const {
    if (length.IsFinite()) {
        if (length.GetFinite() == 0) {
            throw IndexOutOfRange("LazySequence is empty");
        }
        return Get(length.GetFinite() - 1);
    }
    if (length.GetFinite() == 0) {
        throw LogicError("Transfinite LazySequence has no last element");
    }
    return Get(length);
}

template<class T>
T LazySequence<T>::Get(int index) const {
    MaterializeTo(index);
    return materialized->Get(index);
}

template<class T>
T LazySequence<T>::Get(const Ordinal& index) const {
    if (index.IsFinite()) {
        return Get(index.GetFinite());
    }
    if (!OrdinalIndexing::IsElementIndexInsideLength(index, length)) {
        throw IndexOutOfRange("Ordinal index is a boundary or out of range");
    }
    if (!generator) {
        throw IndexOutOfRange("LazySequence has no generator for transfinite indexing");
    }
    return generator->Get(index);
}

template<class T>
LazySequence<T>* LazySequence<T>::GetSubsequence(int startIndex, int endIndex) const {
    if (startIndex < 0 || endIndex < 0 || startIndex > endIndex) {
        throw IndexOutOfRange("LazySequence::GetSubsequence indices are invalid");
    }
    if (length.IsFinite() && endIndex >= length.GetFinite()) {
        throw IndexOutOfRange("LazySequence::GetSubsequence end is out of range");
    }
    LazySequence<T>* skipped = Skip(startIndex);
    LazySequence<T>* result = skipped->Take(endIndex - startIndex + 1);
    delete skipped;
    return result;
}

template<class T>
int LazySequence<T>::GetLength() const {
    if (!length.IsFinite()) {
        throw LogicError("LazySequence is infinite; use GetOrdinalLength()");
    }
    return length.GetFinite();
}

template<class T>
Ordinal LazySequence<T>::GetOrdinalLength() const {
    return length;
}

template<class T>
bool LazySequence<T>::HasFiniteLength() const {
    return length.IsFinite();
}

template<class T>
int LazySequence<T>::GetMaterializedCount() const {
    return materialized->GetLength();
}

template<class T>
LazySequence<T>* LazySequence<T>::Append(T item) {
    Ordinal newLength = length + Ordinal::Number(1);
    return new LazySequence<T>(new AppendGenerator<T>(*this, item),
                               newLength);
}

template<class T>
LazySequence<T>* LazySequence<T>::Prepend(T item) {
    Ordinal newLength = Ordinal::Number(1) + length;
    return new LazySequence<T>(new PrependGenerator<T>(*this, item),
                               newLength);
}

template<class T>
LazySequence<T>* LazySequence<T>::InsertAt(T item, int index) {
    if (index < 0) {
        throw IndexOutOfRange("LazySequence::InsertAt negative index");
    }
    if (length.IsFinite() && index > length.GetFinite()) {
        throw IndexOutOfRange("LazySequence::InsertAt index is out of finite range");
    }
    Ordinal newLength = length;
    if (length.IsFinite()) {
        newLength = Ordinal::Number(length.GetFinite() + 1);
    }
    return new LazySequence<T>(new InsertGenerator<T>(*this, item, index),
                               newLength);
}

template<class T>
LazySequence<T>* LazySequence<T>::Concat(Sequence<T>* other) const {
    if (!other) {
        throw InvalidArgument("LazySequence::Concat other is null");
    }
    LazySequence<T> temporary(other);
    return Concat(&temporary);
}

template<class T>
LazySequence<T>* LazySequence<T>::Concat(const LazySequence<T>* other) const {
    if (!other) {
        throw InvalidArgument("LazySequence::Concat other is null");
    }
    Ordinal resultLength = length + other->length;
    return new LazySequence<T>(
        new ConcatGenerator<T>(*this, *other),
        resultLength
    );
}

template<class T>
LazySequence<T>* LazySequence<T>::Take(int count) const {
    if (count < 0) {
        throw InvalidArgument("LazySequence::Take count cannot be negative");
    }
    if (count == 0) {
        return new LazySequence<T>();
    }
    Ordinal resultLength = Ordinal::Number(count);
    if (length.IsFinite()) {
        resultLength = Ordinal::Number(count < length.GetFinite()
                                       ? count
                                       : length.GetFinite());
    }
    return new LazySequence<T>(new TakeGenerator<T>(*this, count),
                               resultLength);
}

template<class T>
LazySequence<T>* LazySequence<T>::Skip(int count) const {
    if (count < 0) {
        throw InvalidArgument("LazySequence::Skip count cannot be negative");
    }
    Ordinal resultLength = length;
    if (length.IsFinite()) {
        int finite = length.GetFinite();
        resultLength = Ordinal::Number(count >= finite ? 0 : finite - count);
    }
    return new LazySequence<T>(new SkipGenerator<T>(*this, count),
                               resultLength);
}

template<class T>
LazySequence<T>* LazySequence<T>::Where(bool (*predicate)(T)) const {
    if (!predicate) {
        throw InvalidArgument("LazySequence::Where predicate is null");
    }
    if (!HasFiniteLength()) {
        throw LogicError("LazySequence::Where requires finite source");
    }
    LazySequence<T>* result = new LazySequence<T>();
    try {
        int sourceLength = GetLength();
        for (int i = 0; i < sourceLength; i++) {
            T item = Get(i);
            if (predicate(item)) {
                result->AppendMaterialized(item);
            }
        }
        result->length = Ordinal::Number(result->materialized->GetLength());
        return result;
    } catch (...) {
        delete result;
        throw;
    }
}

template<class T>
template<class U>
LazySequence<U>* LazySequence<T>::Map(U (*mapper)(T)) const {
    if (!mapper) {
        throw InvalidArgument("LazySequence::Map mapper is null");
    }
    return new LazySequence<U>(new MapGenerator<T, U>(*this, mapper),
                               length);
}

template<class T>
template<class U>
LazySequence<Pair<T, U>>* LazySequence<T>::Zip(const LazySequence<U>* other) const {
    if (!other) {
        throw InvalidArgument("LazySequence::Zip other is null");
    }
    Ordinal resultLength = MinLength(length, other->GetOrdinalLength());
    return new LazySequence<Pair<T, U>>(
        new ZipGenerator<T, U>(*this, *other),
        resultLength
    );
}

template<class T>
template<class U>
U LazySequence<T>::Reduce(U (*reducer)(U, T), U initial) const {
    if (!reducer) {
        throw InvalidArgument("LazySequence::Reduce reducer is null");
    }
    if (!length.IsFinite()) {
        throw LogicError("LazySequence::Reduce requires finite length");
    }
    U result = initial;
    for (int i = 0; i < length.GetFinite(); i++) {
        result = reducer(result, Get(i));
    }
    return result;
}
