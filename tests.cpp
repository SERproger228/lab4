#include <iostream>
#include <string>
#include "ListSequence.h"
#include "OrdinalIndexing.h"
#include "Stream.h"
#include "tests.h"

static int passed = 0;
static int failed = 0;

static void check(bool condition, const std::string& name) {
    if (condition) {
        std::cout << "  [PASS] " << name << "\n";
        passed++;
    } else {
        std::cout << "  [FAIL] " << name << "\n";
        failed++;
    }
}

#define CHECK_THROW(expr, ExcType, name) \
    do { \
        bool threw = false; \
        try { (void)(expr); } catch (const ExcType&) { threw = true; } \
        check(threw, (name)); \
    } while (0)

static int squareInt(int x) { return x * x; }
static int timesTen(int x) { return x * 10; }
static int throwsIndexOnTwoMapper(int x) {
    if (x == 2) {
        throw IndexOutOfRange("mapper test exception");
    }
    return x;
}
static bool isEven(int x) { return x % 2 == 0; }
static bool throwsIndexOnTwo(int x) {
    if (x == 2) {
        throw IndexOutOfRange("predicate test exception");
    }
    return true;
}
static int sumInt(int acc, int item) { return acc + item; }

static int nextFibonacci(const Sequence<int>* previous) {
    int count = previous->GetLength();
    return previous->Get(count - 1) + previous->Get(count - 2);
}

static int sumPreviousItems(const Sequence<int>* previous) {
    int result = 0;
    for (int i = 0; i < previous->GetLength(); i++) {
        result += previous->Get(i);
    }
    return result;
}

class CountingGenerator : public IGenerator<int> {
private:
    int* calls;

public:
    explicit CountingGenerator(int* calls) : IGenerator<int>(), calls(calls) {
        if (!calls) {
            throw InvalidArgument("CountingGenerator calls pointer is null");
        }
    }

    CountingGenerator(const CountingGenerator& other)
        : IGenerator<int>(other), calls(other.calls) {}

    int GetNext() override {
        (*calls)++;
        int result = this->nextIndex;
        this->nextIndex++;
        return result;
    }

    bool HasNext() const override {
        return true;
    }

    IGenerator<int>* Clone() const override {
        return new CountingGenerator(*this);
    }
};

class FiniteCountingGenerator : public IGenerator<int> {
private:
    int* calls;
    int limit;

public:
    FiniteCountingGenerator(int* calls, int limit)
        : IGenerator<int>(), calls(calls), limit(limit) {
        if (!calls) {
            throw InvalidArgument("FiniteCountingGenerator calls pointer is null");
        }
        if (limit < 0) {
            throw InvalidArgument("FiniteCountingGenerator limit is negative");
        }
    }

    FiniteCountingGenerator(const FiniteCountingGenerator& other)
        : IGenerator<int>(other), calls(other.calls), limit(other.limit) {}

    int GetNext() override {
        if (!HasNext()) {
            throw IndexOutOfRange("FiniteCountingGenerator is exhausted");
        }
        (*calls)++;
        int result = this->nextIndex;
        this->nextIndex++;
        return result;
    }

    bool HasNext() const override {
        return this->nextIndex < limit;
    }

    IGenerator<int>* Clone() const override {
        return new FiniteCountingGenerator(*this);
    }
};

static void testOrdinal() {
    std::cout << "\n=== Ordinal ===\n";
    Ordinal five = Ordinal::Number(5);
    Ordinal ten = Ordinal::Number(10);
    Ordinal omega = Ordinal::Omega();
    Ordinal omegaPlusFive = Ordinal::From(1, 5);
    Ordinal twoOmega = Ordinal::From(2, 0);

    check((five + ten) == Ordinal::Number(15), "5 + 10 = 15");
    check(five < omega, "5 < omega");
    check(omega < omegaPlusFive, "omega < omega + 5");
    check(omegaPlusFive < twoOmega, "omega + 5 < 2*omega");
    check((five + omega) == omega, "5 + omega = omega");
    check((omega + five) == omegaPlusFive, "omega + 5 = omega + 5");
    check((omega + omega) == twoOmega, "omega + omega = 2*omega");
    check((omegaPlusFive + omega) == twoOmega, "(omega + 5) + omega = 2*omega");
    check((omega + five) != (five + omega), "ordinal addition is not commutative");
    check((Ordinal::Number(10) - Ordinal::Number(3)) == Ordinal::Number(7), "10 - 3 = 7");
    CHECK_THROW(Ordinal::Number(3) - Ordinal::Number(10), LogicError, "invalid finite subtraction throws");
    CHECK_THROW(omegaPlusFive - omega, LogicError, "unsupported transfinite subtraction throws");
    CHECK_THROW(Ordinal::Number(-1), InvalidArgument, "Ordinal::Number rejects negative value");
    CHECK_THROW(Ordinal::From(-1, 0), InvalidArgument, "Ordinal::From rejects negative omega");
    CHECK_THROW(Ordinal::From(0, -1), InvalidArgument, "Ordinal::From rejects negative finite part");

    Ordinal omegaPlusThree = Ordinal::From(1, 3);
    check(OrdinalIndexing::IsElementIndexInsideLength(Ordinal::Number(99), omegaPlusThree),
          "finite index is inside omega+3");
    check(!OrdinalIndexing::IsElementIndexInsideLength(Ordinal::Omega(), omegaPlusThree),
          "omega boundary is not an element");
    check(OrdinalIndexing::IsElementIndexInsideLength(Ordinal::From(1, 3), omegaPlusThree),
          "omega+3 is last element of omega+3");
    check(!OrdinalIndexing::IsElementIndexInsideLength(Ordinal::From(1, 4), omegaPlusThree),
          "omega+4 is outside omega+3");

    Ordinal local;
    check(OrdinalIndexing::TryTranslateAfterPrefix(Ordinal::Number(3), Ordinal::Number(5), local)
          && local == Ordinal::Number(2),
          "translate after finite prefix");
    check(OrdinalIndexing::TryTranslateAfterPrefix(Ordinal::Number(3), Ordinal::From(1, 1), local)
          && local == Ordinal::From(1, 1),
          "finite prefix is absorbed before omega");
    check(OrdinalIndexing::TryTranslateAfterPrefix(Ordinal::Omega(), Ordinal::From(1, 2), local)
          && local == Ordinal::Number(1),
          "translate same omega coefficient after boundary");
    check(OrdinalIndexing::TryTranslateAfterPrefix(Ordinal::From(1, 3), Ordinal::From(2, 5), local)
          && local == Ordinal::From(1, 5),
          "translate after smaller transfinite prefix");
}

static void testGenerators() {
    std::cout << "\n=== Generators ===\n";
    int data[] = {4, 5};
    MutableArraySequence<int> seq(data, 2);
    SequenceGenerator<int> finite(&seq);
    check(finite.HasNext(), "SequenceGenerator starts with next element");
    check(finite.GetNext() == 4, "SequenceGenerator first value");
    check(finite.GetNext() == 5, "SequenceGenerator second value");
    check(!finite.HasNext(), "SequenceGenerator ends");
    CHECK_THROW(finite.GetNext(),
                IndexOutOfRange,
                "SequenceGenerator GetNext throws after end");

    ArithmeticGenerator<int> counter(0, 1);
    check(counter.GetNext() == 0, "ArithmeticGenerator first value");
    check(counter.GetNext() == 1, "ArithmeticGenerator second value");
    check(counter.GetNext() == 2, "ArithmeticGenerator third value");
    IGenerator<int>* clone = counter.Clone();
    check(counter.GetNext() == 3, "original generator continues independently");
    check(clone->GetNext() == 3, "clone has same saved state");
    delete clone;

    ArithmeticGenerator<int> finiteCounter(10, 2, Ordinal::Number(2));
    check(finiteCounter.HasNext(), "finite ArithmeticGenerator starts non-empty");
    check(finiteCounter.GetNext() == 10, "finite ArithmeticGenerator first value");
    check(finiteCounter.HasNext(), "finite ArithmeticGenerator has second value");
    check(finiteCounter.GetNext() == 12, "finite ArithmeticGenerator second value");
    check(!finiteCounter.HasNext(), "finite ArithmeticGenerator ends at limit");
    CHECK_THROW(finiteCounter.GetNext(),
                IndexOutOfRange,
                "finite ArithmeticGenerator throws after limit");

    int seedData[] = {1, 1};
    MutableArraySequence<int> seed(seedData, 2);
    RecurrentGenerator<int> fib(nextFibonacci, &seed, Ordinal::Number(6));
    check(fib.GetNext() == 1, "Fibonacci seed first");
    check(fib.GetNext() == 1, "Fibonacci seed second");
    check(fib.GetNext() == 2, "Fibonacci recurrent value");
    check(fib.GetNext() == 3, "Fibonacci next recurrent value");
    check(fib.GetNext() == 5, "Fibonacci fifth sequential value");
    check(fib.GetNext() == 8, "Fibonacci sixth sequential value");
    check(!fib.HasNext(), "finite RecurrentGenerator ends at limit");
    CHECK_THROW(fib.GetNext(),
                IndexOutOfRange,
                "finite RecurrentGenerator throws after limit");

    RecurrentGenerator<int> cloneSource(nextFibonacci, &seed, Ordinal::Number(6));
    check(cloneSource.GetNext() == 1, "Recurrent clone source first");
    check(cloneSource.GetNext() == 1, "Recurrent clone source second");
    check(cloneSource.GetNext() == 2, "Recurrent clone source third");
    IGenerator<int>* recurrentClone = cloneSource.Clone();
    check(cloneSource.GetNext() == 3, "Recurrent original continues after clone");
    check(recurrentClone->GetNext() == 3, "Recurrent clone keeps same sequential state");
    check(cloneSource.GetNext() == 5, "Recurrent original next independent value");
    check(recurrentClone->GetNext() == 5, "Recurrent clone next independent value");
    delete recurrentClone;

    CHECK_THROW(RecurrentGenerator<int>(nullptr, &seed, Ordinal::Number(3)),
                InvalidArgument,
                "RecurrentGenerator rejects null rule");
    CHECK_THROW(RecurrentGenerator<int>(nextFibonacci, nullptr, Ordinal::Number(3)),
                InvalidArgument,
                "RecurrentGenerator rejects null seed");
}

static void testLazySequence() {
    std::cout << "\n=== LazySequence ===\n";
    LazySequence<int> naturals(new ArithmeticGenerator<int>(0, 1), Ordinal::Omega());
    check(naturals.GetMaterializedCount() == 0, "nothing materialized before Get");
    check(naturals.Get(5) == 5, "Get(5) from infinite sequence");
    check(naturals.GetMaterializedCount() == 6, "Get(5) materializes 0..5 only");
    check(naturals.Get(2) == 2, "old element can be read again");
    check(naturals.GetMaterializedCount() == 6, "cached element does not regenerate");

    int generatorCalls = 0;
    LazySequence<int> counted(new CountingGenerator(&generatorCalls), Ordinal::Omega());
    check(counted.Get(5) == 5, "CountingGenerator sequence Get(5)");
    check(generatorCalls == 6, "LazySequence calls GetNext exactly through requested index");
    check(counted.Get(2) == 2, "CountingGenerator cached old value");
    check(generatorCalls == 6, "cached old value does not call GetNext");
    check(counted.Get(5) == 5, "CountingGenerator cached same value");
    check(generatorCalls == 6, "cached same value does not call GetNext");
    check(counted.Get(7) == 7, "CountingGenerator extends cache later");
    check(generatorCalls == 8, "LazySequence calls GetNext only for missing values");

    CHECK_THROW(naturals.GetLength(), LogicError, "infinite GetLength throws");
    check(naturals.Get(Ordinal::Number(5)) == 5, "finite ordinal delegates to finite Get");
    CHECK_THROW(naturals.Get(Ordinal::Omega()),
                IndexOutOfRange,
                "omega is a virtual limit boundary");
    CHECK_THROW(naturals.Get(Ordinal::From(1, 1)),
                IndexOutOfRange,
                "omega+1 is beyond a sequence of length omega");

    LazySequence<int>* firstFive = naturals.Take(5);
    check(firstFive->GetLength() == 5, "Take(5) has finite length");
    check(firstFive->Get(4) == 4, "Take(5) last requested value");
    CHECK_THROW(firstFive->Get(5), IndexOutOfRange, "Take(5) rejects index after result");
    check(firstFive->Reduce<int>(sumInt, 0) == 10, "Reduce over Take(5)");
    delete firstFive;

    LazySequence<int>* skipped = naturals.Skip(10);
    check(skipped->Get(0) == 10, "Skip(10) first value is 10");
    delete skipped;

    LazySequence<int>* mapped = naturals.Map<int>(squareInt);
    check(mapped->GetMaterializedCount() == 0, "Map is lazy before Get");
    check(mapped->Get(4) == 16, "Map squares lazily");
    delete mapped;

    int filterData[] = {0, 1, 2, 3, 4, 5, 6};
    LazySequence<int> finiteFilterSource(filterData, 7);
    LazySequence<int>* evens = finiteFilterSource.Where(isEven);
    check(evens->GetLength() == 4, "Where eager result length");
    check(evens->GetOrdinalLength() == Ordinal::Number(4), "Where eager ordinal length");
    check(evens->GetMaterializedCount() == 4, "Where eager materializes result");
    check(evens->Get(0) == 0, "Where first even");
    check(evens->Get(2) == 4, "Where third even");
    delete evens;

    int noMatchData[] = {1, 3, 5};
    LazySequence<int> noMatchSource(noMatchData, 3);
    LazySequence<int>* noMatches = noMatchSource.Where(isEven);
    check(noMatches->GetLength() == 0, "Where empty result has exact zero length");
    CHECK_THROW(noMatches->Get(0), IndexOutOfRange, "Where empty result has no first item");
    delete noMatches;

    int allMatchData[] = {2, 4, 6};
    LazySequence<int> allMatchSource(allMatchData, 3);
    LazySequence<int>* allMatches = allMatchSource.Where(isEven);
    check(allMatches->GetLength() == 3, "Where all-match result length");
    check(allMatches->GetMaterializedCount() == 3, "Where all-match materialized count");
    delete allMatches;

    int finiteWhereCalls = 0;
    LazySequence<int> finiteCounted(
        new FiniteCountingGenerator(&finiteWhereCalls, 5),
        Ordinal::Number(5)
    );
    LazySequence<int>* countedEvens = finiteCounted.Where(isEven);
    check(finiteWhereCalls == 5, "Where fully materializes finite source eagerly");
    check(countedEvens->GetLength() == 3
          && countedEvens->Get(0) == 0
          && countedEvens->Get(2) == 4,
          "Where eager counted result values");
    delete countedEvens;

    CHECK_THROW(naturals.Where(isEven),
                LogicError,
                "Where rejects infinite source");

    LazySequence<int>* prepended = naturals.Prepend(99);
    check(prepended->Get(0) == 99, "Prepend first value");
    check(prepended->Get(1) == 0, "Prepend then original sequence");
    check(prepended->GetOrdinalLength() == Ordinal::Omega(), "Prepend finite to omega keeps ordinal omega");
    delete prepended;

    int finiteData[] = {1, 2, 3};
    LazySequence<int> finite(finiteData, 3);
    LazySequence<int>* finiteSkipped = finite.Skip(1);
    check(finiteSkipped->GetLength() == 2, "Skip finite source length");
    check(finiteSkipped->Get(0) == 2, "Skip finite source first value");
    delete finiteSkipped;

    LazySequence<int>* appended = finite.Append(4);
    check(appended->GetLength() == 4, "Append finite length");
    check(appended->Get(3) == 4, "Append finite value");
    delete appended;

    LazySequence<int>* insertedAtStart = finite.InsertAt(99, 0);
    check(insertedAtStart->GetLength() == 4, "InsertAt beginning length");
    check(insertedAtStart->Get(0) == 99 && insertedAtStart->Get(1) == 1,
          "InsertAt beginning values");
    delete insertedAtStart;

    LazySequence<int>* inserted = finite.InsertAt(99, 1);
    check(inserted->GetLength() == 4, "InsertAt length");
    check(inserted->Get(1) == 99, "InsertAt value");
    check(inserted->Get(2) == 2, "InsertAt keeps suffix");
    delete inserted;

    LazySequence<int>* insertedAtEnd = finite.InsertAt(99, 3);
    check(insertedAtEnd->GetLength() == 4, "InsertAt end length");
    check(insertedAtEnd->Get(3) == 99, "InsertAt end value");
    delete insertedAtEnd;

    int otherData[] = {10, 20};
    LazySequence<int> other(otherData, 2);
    LazySequence<int>* concat = finite.Concat(&other);
    check(concat->GetLength() == 5, "Concat finite length");
    check(concat->Get(3) == 10, "Concat first element from right side");
    delete concat;

    LazySequence<Pair<int, int>>* zipped = finite.Zip<int>(&other);
    check(zipped->GetLength() == 2, "Zip length is minimum finite length");
    check(zipped->Get(1).First() == 2 && zipped->Get(1).Second() == 20, "Zip values");
    delete zipped;

    check(finite.GetLast() == 3, "GetLast finite");
    CHECK_THROW(naturals.GetLast(), LogicError, "GetLast infinite throws");
    CHECK_THROW(finite.Get(10), IndexOutOfRange, "finite out-of-range throws");
    CHECK_THROW(finite.InsertAt(0, -1), IndexOutOfRange, "negative InsertAt throws");
    CHECK_THROW(finite.Map<int>(nullptr), InvalidArgument, "null mapper throws");
    CHECK_THROW(finite.Where(nullptr), InvalidArgument, "null predicate throws");

    LazySequence<int> empty;
    CHECK_THROW(empty.GetFirst(), IndexOutOfRange, "empty sequence GetFirst throws");
    Sequence<int>* nullSequence = nullptr;
    CHECK_THROW(LazySequence<int>(nullSequence), InvalidArgument, "null source sequence throws");
    IGenerator<int>* nullGenerator = nullptr;
    CHECK_THROW(LazySequence<int>(nullGenerator, Ordinal::Omega()), InvalidArgument, "null generator throws");
    int recurrentSeedData[] = {1, 2, 3};
    MutableArraySequence<int> ordinarySeed(recurrentSeedData, 3);
    CHECK_THROW(LazySequence<int>(nullptr, &ordinarySeed, Ordinal::Number(3)),
                InvalidArgument,
                "null recurrent rule throws");
    CHECK_THROW(LazySequence<int>(nextFibonacci, static_cast<Sequence<int>*>(nullptr), Ordinal::Number(3)),
                InvalidArgument,
                "null recurrent seed throws");
    LazySequence<int>* takeZero = naturals.Take(0);
    check(takeZero->GetLength() == 0, "Take(0) is empty");
    check(takeZero->GetOrdinalLength() == Ordinal::Zero(), "Take(0) ordinal length is zero");
    check(takeZero->GetMaterializedCount() == 0, "Take(0) has no materialized cache");
    CHECK_THROW(takeZero->Get(0),
                IndexOutOfRange,
                "Take(0) has no first element");
    delete takeZero;
    CHECK_THROW(naturals.Take(-1), InvalidArgument, "Take(-1) throws");
    LazySequence<int>* skipAll = finite.Skip(3);
    check(skipAll->GetLength() == 0, "Skip exactly finite length is empty");
    delete skipAll;
    CHECK_THROW(naturals.Skip(-1), InvalidArgument, "Skip(-1) throws");

    CHECK_THROW(finite.Where(throwsIndexOnTwo),
                IndexOutOfRange,
                "Where propagates predicate exception eagerly");

    int adapterData[] = {5, 6, 7};
    MutableArraySequence<int> mutableArray(adapterData, 3);
    ImmutableListSequence<int> immutableList(adapterData, 3);
    LazySequence<int> fromMutableArray(&mutableArray);
    LazySequence<int> fromImmutableList(&immutableList);
    mutableArray.Append(99);
    check(fromMutableArray.GetLength() == 3
          && fromMutableArray.Get(2) == 7,
          "LazySequence adapts MutableArraySequence by value");
    check(fromImmutableList.GetLength() == 3
          && fromImmutableList.Get(2) == 7,
          "LazySequence adapts ImmutableListSequence by value");
}

static void testTransfiniteOrdinalGet() {
    std::cout << "\n=== Transfinite ordinal Get ===\n";

    LazySequence<int> a(new ArithmeticGenerator<int>(0, 1), Ordinal::Omega());
    LazySequence<int> b(new ArithmeticGenerator<int>(100, 1), Ordinal::Omega());
    LazySequence<int>* c = a.Concat(&b);
    check(c->GetOrdinalLength() == Ordinal::From(2, 0), "omega + omega length is 2*omega");
    check(c->Get(0) == 0, "concat two omega finite Get(0)");
    check(c->Get(5) == 5, "concat two omega finite Get(5)");
    int topMaterialized = c->GetMaterializedCount();
    check(c->Get(Ordinal::From(1, 1)) == 100, "omega+1 addresses second omega block first item");
    check(c->Get(Ordinal::From(1, 2)) == 101, "omega+2 addresses second omega block second item");
    check(c->Get(Ordinal::From(1, 5)) == 104, "omega+5 addresses second omega block fifth item");
    check(c->GetMaterializedCount() == topMaterialized,
          "transfinite Get does not fill top-level sequential cache");
    CHECK_THROW(c->Get(Ordinal::Omega()), IndexOutOfRange, "omega boundary in concat throws");
    CHECK_THROW(c->Get(Ordinal::From(2, 0)), IndexOutOfRange, "2*omega boundary throws");
    CHECK_THROW(c->Get(Ordinal::From(2, 1)), IndexOutOfRange, "2*omega+1 is out of range");

    LazySequence<int> third(new ArithmeticGenerator<int>(1000, 1), Ordinal::Omega());
    LazySequence<int>* three = c->Concat(&third);
    check(three->GetOrdinalLength() == Ordinal::From(3, 0), "three omega blocks length is 3*omega");
    check(three->Get(Ordinal::From(1, 1)) == 100, "three omega blocks omega+1");
    check(three->Get(Ordinal::From(1, 4)) == 103, "three omega blocks omega+4");
    check(three->Get(Ordinal::From(2, 1)) == 1000, "three omega blocks 2*omega+1");
    check(three->Get(Ordinal::From(2, 3)) == 1002, "three omega blocks 2*omega+3");
    CHECK_THROW(three->Get(Ordinal::Omega()), IndexOutOfRange, "three omega blocks omega boundary");
    CHECK_THROW(three->Get(Ordinal::From(2, 0)), IndexOutOfRange, "three omega blocks 2*omega boundary");
    CHECK_THROW(three->Get(Ordinal::From(3, 0)), IndexOutOfRange, "three omega blocks 3*omega boundary");
    delete three;

    int finiteTailData[] = {7, 8, 9};
    LazySequence<int> finiteTail(finiteTailData, 3);
    LazySequence<int>* withTail = a.Concat(&finiteTail);
    LazySequence<int>* mixed = withTail->Concat(&b);
    check(mixed->GetOrdinalLength() == Ordinal::From(2, 0), "omega + finite + omega length is 2*omega");
    check(mixed->Get(Ordinal::From(1, 1)) == 7, "mixed omega+1 is finite tail first");
    check(mixed->Get(Ordinal::From(1, 2)) == 8, "mixed omega+2 is finite tail second");
    check(mixed->Get(Ordinal::From(1, 3)) == 9, "mixed omega+3 is finite tail third");
    check(mixed->Get(Ordinal::From(1, 4)) == 100, "mixed omega+4 is next omega first");
    check(mixed->Get(Ordinal::From(1, 5)) == 101, "mixed omega+5 is next omega second");
    delete mixed;
    delete withTail;

    int finitePrefixData[] = {10, 20, 30};
    LazySequence<int> finitePrefix(finitePrefixData, 3);
    LazySequence<int>* prefixed = finitePrefix.Concat(&a);
    LazySequence<int>* finitePrefixResult = prefixed->Concat(&b);
    check(finitePrefixResult->GetOrdinalLength() == Ordinal::From(2, 0),
          "finite prefix plus two omega blocks length is 2*omega");
    check(finitePrefixResult->Get(0) == 10, "finite prefix Get(0)");
    check(finitePrefixResult->Get(1) == 20, "finite prefix Get(1)");
    check(finitePrefixResult->Get(2) == 30, "finite prefix Get(2)");
    check(finitePrefixResult->Get(3) == 0, "finite prefix then first omega");
    check(finitePrefixResult->Get(5) == 2, "finite prefix finite index inside first omega");
    check(finitePrefixResult->Get(Ordinal::From(1, 1)) == 100,
          "finite prefix does not create false omega boundary");
    check(finitePrefixResult->Get(Ordinal::From(1, 3)) == 102,
          "finite prefix omega+3 reaches second omega");
    delete finitePrefixResult;
    delete prefixed;

    LazySequence<int>* appended = a.Append(999);
    check(appended->GetOrdinalLength() == Ordinal::From(1, 1), "Append after omega length is omega+1");
    check(appended->Get(0) == 0, "Append after omega finite Get(0)");
    check(appended->Get(10) == 10, "Append after omega finite Get(10)");
    check(appended->Get(Ordinal::From(1, 1)) == 999, "Append after omega reachable at omega+1");
    check(appended->GetLast() == 999, "Append after omega GetLast");
    CHECK_THROW(appended->Get(Ordinal::Omega()), IndexOutOfRange, "Append after omega boundary throws");
    CHECK_THROW(appended->Get(Ordinal::From(1, 2)), IndexOutOfRange, "Append after omega+2 out of range");
    delete appended;

    LazySequence<int>* prepended = a.Prepend(999);
    check(prepended->GetOrdinalLength() == Ordinal::Omega(), "Prepend before omega keeps length omega");
    check(prepended->Get(0) == 999, "Prepend before omega finite first");
    check(prepended->Get(1) == 0, "Prepend before omega original first");
    check(prepended->Get(2) == 1, "Prepend before omega original second");
    CHECK_THROW(prepended->Get(Ordinal::Omega()), IndexOutOfRange, "Prepend omega boundary throws");
    delete prepended;

    LazySequence<int>* mapped = c->Map<int>(timesTen);
    check(mapped->GetOrdinalLength() == Ordinal::From(2, 0), "Map keeps ordinal length");
    check(mapped->Get(Ordinal::From(1, 1)) == 1000, "Map keeps omega+1 position");
    check(mapped->Get(Ordinal::From(1, 3)) == 1020, "Map keeps omega+3 position");
    delete mapped;

    LazySequence<int>* skipped = c->Skip(3);
    check(skipped->GetOrdinalLength() == Ordinal::From(2, 0), "Skip finite count keeps 2*omega length");
    check(skipped->Get(0) == 3, "Skip finite first value");
    check(skipped->Get(1) == 4, "Skip finite second value");
    check(skipped->Get(Ordinal::From(1, 1)) == 100, "Skip keeps second omega omega+1");
    check(skipped->Get(Ordinal::From(1, 2)) == 101, "Skip keeps second omega omega+2");
    delete skipped;

    LazySequence<int>* inserted = c->InsertAt(999, 2);
    check(inserted->Get(0) == 0, "InsertAt before omega finite Get(0)");
    check(inserted->Get(1) == 1, "InsertAt before omega finite Get(1)");
    check(inserted->Get(2) == 999, "InsertAt before omega inserted value");
    check(inserted->Get(3) == 2, "InsertAt before omega shifted source");
    check(inserted->Get(Ordinal::From(1, 1)) == 100, "InsertAt keeps second omega block");
    check(inserted->GetOrdinalLength() == Ordinal::From(2, 0), "InsertAt keeps 2*omega length");
    delete inserted;

    CHECK_THROW(c->Where(isEven),
                LogicError,
                "Where rejects transfinite source");

    int finiteFilteredData[] = {1, 2, 3, 4};
    LazySequence<int> finiteFilteredSource(finiteFilteredData, 4);
    LazySequence<int>* filteredLeft = finiteFilteredSource.Where(isEven);
    int rightData[] = {90, 91};
    LazySequence<int> finiteRight(rightData, 2);
    LazySequence<int>* filteredConcat = filteredLeft->Concat(&finiteRight);
    check(filteredConcat->GetLength() == 4, "Concat after Where has exact length");
    check(filteredConcat->Get(0) == 2, "Concat after Where first filtered item");
    check(filteredConcat->Get(1) == 4, "Concat after Where second filtered item");
    check(filteredConcat->Get(2) == 90, "Concat after Where first right item");
    check(filteredConcat->Get(3) == 91, "Concat after Where right suffix");
    CHECK_THROW(filteredConcat->Get(4), IndexOutOfRange, "Concat after Where ends at exact length");
    delete filteredConcat;
    delete filteredLeft;

    LazySequence<int> cLeft(new ArithmeticGenerator<int>(1000, 1), Ordinal::Omega());
    LazySequence<int> dRight(new ArithmeticGenerator<int>(2000, 1), Ordinal::Omega());
    LazySequence<int>* cd = cLeft.Concat(&dRight);
    LazySequence<Pair<int, int>>* transfiniteZip = c->Zip<int>(cd);
    check(transfiniteZip->GetOrdinalLength() == Ordinal::From(2, 0),
          "Zip keeps exact transfinite minimum length");
    Pair<int, int> zippedOrdinal = transfiniteZip->Get(Ordinal::From(1, 1));
    check(zippedOrdinal.First() == 100 && zippedOrdinal.Second() == 2000,
          "Zip transfinite omega+1 pairs second blocks");
    delete transfiniteZip;
    delete cd;

    LazySequence<int> empty;
    LazySequence<int>* emptyLeft = empty.Concat(&a);
    LazySequence<int>* emptyRight = a.Concat(&empty);
    check(emptyLeft->GetOrdinalLength() == Ordinal::Omega(), "empty.Concat(A) length is omega");
    check(emptyLeft->Get(5) == 5, "empty.Concat(A) value");
    check(emptyRight->GetOrdinalLength() == Ordinal::Omega(), "A.Concat(empty) length is omega");
    check(emptyRight->Get(5) == 5, "A.Concat(empty) value");
    CHECK_THROW(emptyLeft->Get(Ordinal::Omega()), IndexOutOfRange, "empty.Concat(A) omega boundary");
    CHECK_THROW(emptyRight->Get(Ordinal::Omega()), IndexOutOfRange, "A.Concat(empty) omega boundary");
    delete emptyLeft;
    delete emptyRight;

    check(c->Get(Ordinal::From(1, 1)) == 100, "source concat works before copy");
    LazySequence<int> copied(*c);
    delete c;
    check(copied.Get(Ordinal::From(1, 1)) == 100, "copied concat keeps omega+1 after original delete");
    check(copied.Get(Ordinal::From(1, 3)) == 102, "copied concat keeps independent generator tree");

    LazySequence<int> finiteEmpty;
    CHECK_THROW(finiteEmpty.GetLast(), IndexOutOfRange, "GetLast empty finite throws");
    int lastData[] = {1, 2, 3};
    LazySequence<int> lastFinite(lastData, 3);
    check(lastFinite.GetLast() == 3, "GetLast finite list");
    CHECK_THROW(a.GetLast(), LogicError, "GetLast omega without finite tail throws");
    LazySequence<int>* omegaPlusOne = a.Append(777);
    check(omegaPlusOne->GetLast() == 777, "GetLast omega+1");
    delete omegaPlusOne;
    int extraTailData[] = {11, 12};
    LazySequence<int> extraTail(extraTailData, 2);
    LazySequence<int>* omegaPlusTwo = a.Concat(&extraTail);
    check(omegaPlusTwo->GetLast() == 12, "GetLast omega+2");
    delete omegaPlusTwo;
    CHECK_THROW(copied.GetLast(), LogicError, "GetLast 2*omega throws");
    LazySequence<int>* twoOmegaPlusTwo = copied.Concat(&extraTail);
    check(twoOmegaPlusTwo->GetLast() == 12, "GetLast 2*omega+2");
    delete twoOmegaPlusTwo;
}

static void testStreams() {
    std::cout << "\n=== Stream ===\n";
    int ordinaryData[] = {4, 5, 6};
    MutableArraySequence<int> ordinary(ordinaryData, 3);
    ReadOnlyStream<int> ordinaryInput(&ordinary);
    ordinaryInput.Open();
    check(ordinaryInput.Read() == 4, "ordinary Sequence stream first item");
    check(ordinaryInput.Read() == 5, "ordinary Sequence stream second item");
    check(ordinaryInput.Read() == 6, "ordinary Sequence stream third item");
    check(ordinaryInput.IsEndOfStream(), "ordinary Sequence stream reports end");
    CHECK_THROW(ordinaryInput.Read(),
                EndOfStream,
                "ordinary Sequence stream read after end throws");
    ordinaryInput.Close();

    {
        int ownedSequenceData[] = {1, 2};
        ReadOnlyStream<int> ownedSequenceInput(
            new MutableArraySequence<int>(ownedSequenceData, 2),
            true
        );
        ownedSequenceInput.Open();
        check(ownedSequenceInput.Read() == 1,
              "owned Sequence stream reads before destructor");
        ownedSequenceInput.Close();
    }

    {
        int ownedLazyData[] = {3, 4};
        ReadOnlyStream<int> ownedLazyInput(
            new LazySequence<int>(ownedLazyData, 2),
            true
        );
        ownedLazyInput.Open();
        check(ownedLazyInput.Read() == 3,
              "owned LazySequence stream reads before destructor");
        ownedLazyInput.Close();
    }

    int data[] = {7, 8, 9, 10, 11, 12};
    LazySequence<int> finite(data, 6);
    ReadOnlyStream<int> input(&finite);
    CHECK_THROW(input.Read(), InvalidArgument, "closed ReadOnlyStream throws");
    input.Open();
    check(input.Read() == 7, "Read first item");
    check(input.Read() == 8, "Read second item");
    check(input.GetPosition() == 2, "Read position changes");
    check(input.Seek(5) == 5, "Seek finite inside range");
    check(input.Read() == 12, "Read after seek");
    CHECK_THROW(input.Read(), EndOfStream, "read after end throws");
    CHECK_THROW(input.Seek(-1), IndexOutOfRange, "Seek negative index throws");
    CHECK_THROW(input.Seek(100), IndexOutOfRange, "Seek finite out of range throws");
    input.Close();

    LazySequence<int> naturals(new ArithmeticGenerator<int>(0, 1), Ordinal::Omega());
    ReadOnlyStream<int> infiniteInput(&naturals);
    infiniteInput.Open();
    check(infiniteInput.Seek(100) == 100, "Seek infinite finite index is allowed");
    check(infiniteInput.Read() == 100, "Read after infinite seek");
    infiniteInput.Close();

    int filteredStreamData[] = {0, 1, 2, 3, 4, 5};
    LazySequence<int> finiteForFiltered(filteredStreamData, 6);
    LazySequence<int>* filtered = finiteForFiltered.Where(isEven);
    LazySequence<int>* firstThree = filtered->Take(3);
    ReadOnlyStream<int> filteredInput(firstThree);
    filteredInput.Open();
    int values[3] = {0, 0, 0};
    int count = 0;
    bool loopFinished = true;
    try {
        while (!filteredInput.IsEndOfStream()) {
            if (count < 3) {
                values[count] = filteredInput.Read();
            } else {
                filteredInput.Read();
            }
            count++;
        }
    } catch (const std::exception&) {
        loopFinished = false;
    }
    check(loopFinished, "filtered finite stream loop finishes without exception");
    check(count == 3, "filtered finite stream reads exactly three items");
    check(values[0] == 0 && values[1] == 2 && values[2] == 4, "filtered finite stream values");
    check(filteredInput.IsEndOfStream(), "filtered finite stream reports end by exact length");
    check(filteredInput.GetPosition() == 3, "filtered finite stream position after reads");
    filteredInput.Close();
    delete firstThree;
    delete filtered;

    int streamCallbackData[] = {1, 2, 3};
    LazySequence<int> streamReadSource(streamCallbackData, 3);
    LazySequence<int>* streamMap = streamReadSource.Map<int>(throwsIndexOnTwoMapper);
    ReadOnlyStream<int> callbackRead(streamMap);
    callbackRead.Open();
    check(callbackRead.Read() == 1, "mapped callback stream first value");
    check(!callbackRead.IsEndOfStream(), "IsEndOfStream does not execute mapped callback");
    CHECK_THROW(callbackRead.Read(),
                IndexOutOfRange,
                "Read propagates callback IndexOutOfRange");
    check(callbackRead.GetPosition() == 1, "Read callback exception keeps position");
    callbackRead.Close();
    delete streamMap;

    WriteOnlyStream<int> output;
    CHECK_THROW(output.Write(1), InvalidArgument, "closed WriteOnlyStream throws");
    output.Open();
    check(output.Write(42) == 1, "Write first item");
    check(output.Write(43) == 2, "Write second item");
    check(output.GetPosition() == 2, "Write position changes");
    check(output.Data()->GetLength() == 2, "Write destination length");
    check(output.Data()->Get(0) == 42 && output.Data()->Get(1) == 43, "Write destination values");
    output.Close();
}

static void testMegaConcat() {
    std::cout << "\n=== Mega Concat ===\n";

    int seedItems[] = {1, 2, 3};
    MutableArraySequence<int> seed(seedItems, 3);
    LazySequence<int> A(new SequenceGenerator<int>(&seed), Ordinal::Number(3));
    LazySequence<int> B(new ArithmeticGenerator<int>(0, 1), Ordinal::Omega());
    LazySequence<int> C;
    LazySequence<int> D(
        new RecurrentGenerator<int>(sumPreviousItems, &seed),
        Ordinal::Omega()
    );

    LazySequence<int>* AB = A.Concat(&B);
    LazySequence<int>* ABC = AB->Concat(&C);
    LazySequence<int>* ABCD = ABC->Concat(&D);

    check(ABCD->GetMaterializedCount() == 0,
          "mega concat starts with empty materialized cache");
    check(ABCD->Get(2) == 3,
          "mega concat reads last finite-prefix item");
    check(ABCD->GetMaterializedCount() == 3,
          "mega concat materializes finite prefix only");
    check(ABCD->Get(9) == 6,
          "mega concat reads arithmetic block after finite prefix");
    check(ABCD->GetMaterializedCount() == 10,
          "mega concat materializes requested finite prefix");
    CHECK_THROW(ABCD->Get(Ordinal::Omega()),
                IndexOutOfRange,
                "mega concat rejects first omega boundary");
    check(ABCD->Get(Ordinal::From(1, 1)) == 1,
          "mega concat routes omega+1 to recurrent block");
    check(ABCD->Get(Ordinal::From(1, 4)) == 6,
          "mega concat routes omega+4 to recurrent block");
    CHECK_THROW(ABCD->Get(Ordinal::From(2, 2)),
                IndexOutOfRange,
                "mega concat rejects index beyond 2*omega");
    check(ABCD->GetMaterializedCount() == 10,
          "ordinal mega concat reads do not extend finite cache");
    check(ABCD->GetOrdinalLength() == Ordinal::From(2, 0),
          "mega concat length is 2*omega");

    delete ABCD;
    delete ABC;
    delete AB;
}

static void test2(){
    LazySequence<int> A(new ArithmeticGenerator<int>(0,1), Ordinal::Omega());
    LazySequence<int>* B = A.Map(timesTen);
    LazySequence<int>* C = B->Skip(3);
    check(C->GetMaterializedCount()==0, "xor");
    check(C->Get(0)==30, "correct first element");
    check(C->GetMaterializedCount()==1, "xor");
    check(C->Get(3)==60, "fgmi");
    check(C->GetMaterializedCount()==4, "xor");

    delete B;
    delete C;

}

static void test3(){
    int item[] = {1,2,3,4,5,6};
    MutableArraySequence<int> items(item, 6);
    LazySequence<int> lazy(new SequenceGenerator(&items), Ordinal::Number(6));
    check(lazy.GetMaterializedCount()==0, "dlfkkrg");
    LazySequence<int>* wlazy = lazy.Where(isEven);
    check(wlazy->GetMaterializedCount()==3,"corr not lazy where");
    check(wlazy->Get(0)==2, "geg");
    check(wlazy->Get(1)==4, "geg");
    check(wlazy->Get(2)==6, "geg");

}

static void test4(){
    int item[] = {1,2,3,4,5,6};
    int item1[] = {1,2,3};
    MutableArraySequence<int> items(item, 6);
    MutableArraySequence<int> items1(item1, 3);
    LazySequence<int> lazy(new SequenceGenerator<int>(&items), Ordinal::Number(6));
    LazySequence<int> lazy1(new SequenceGenerator<int>(&items1), Ordinal::Number(3));
    LazySequence<int> lazy2(new ArithmeticGenerator<int>(0, 2), Ordinal::Omega());
    LazySequence<int> lazy3(new ArithmeticGenerator<int>(1, 2), Ordinal::Omega());

    LazySequence<Pair<int, int>>* lazyR1 = lazy1.Zip(&lazy);
    check(lazyR1->GetLength()==3, "geger");
    check(lazyR1->Get(2)==Pair<int, int>(3,3), "grth");

    LazySequence<int>* Clazy = lazy2.Concat(&lazy3);
    LazySequence<Pair<int,int>>* rezyl = Clazy->Zip(&lazy3);
    check(rezyl->GetOrdinalLength()==Ordinal::Omega(), "dfgefg");
    check(rezyl->GetMaterializedCount()==0, "egreg");
    check(rezyl->Get(3)==Pair<int,int>(6,7), "geg");




    
}

bool RunLab4Tests() {
    passed = 0;
    failed = 0;
    testOrdinal();
    testGenerators();
    testLazySequence();
    testTransfiniteOrdinalGet();
    testStreams();
    testMegaConcat();
    test2();
    test3();
    test4();
    std::cout << "\nTests passed: " << passed << ", failed: " << failed << "\n";
    return failed == 0;
}
