#include <iostream>
#include <string>
#include "tests.h"
#include "Generator.h"
#include "LazySequence.h"
#include "Stream.h"
#include "OnlineStats.h"
#include "RunningMedian.h"
#include "BinaryHeap.h"

static int passed = 0;
static int failed = 0;

static void check(bool condition, const std::string& message) {
    if (condition) {
        passed += 1;
        std::cout << "  [PASS] " << message << "\n";
    } else {
        failed += 1;
        std::cout << "  [FAIL] " << message << "\n";
    }
}

#define CHECK_THROW(expr, exType, message)               \
    do {                                                 \
        bool thrown = false;                             \
        try { (void)(expr); }                            \
        catch (const exType&) { thrown = true; }         \
        catch (...) { thrown = false; }                  \
        check(thrown, message);                          \
    } while (0)

static int nextNatural(const Sequence<int>& previous) {
    return previous.GetLast() + 1;
}

static int nextFibonacci(const Sequence<int>& previous) {
    int n = previous.GetLength();
    return previous.Get(n - 1) + previous.Get(n - 2);
}

static int squareInt(int value) {
    return value * value;
}

static bool isEven(int value) {
    return value % 2 == 0;
}

static int sumInt(int acc, int value) {
    return acc + value;
}

static bool greaterInt(int left, int right) {
    return left > right;
}

static bool lessInt(int left, int right) {
    return left < right;
}

static void testCardinal() {
    std::cout << "\n=== Cardinal ===\n";
    Cardinal finite(10);
    Cardinal infinite = Cardinal::Infinity();
    check(finite.IsFinite(), "finite cardinal is finite");
    check(finite.Value() == 10, "finite cardinal stores value");
    check(infinite.IsInfinite(), "infinite cardinal is infinite");
    CHECK_THROW(infinite.Value(), InvalidArgument, "infinite Value throws");
}

static void testGeneratorRules() {
    std::cout << "\n=== Generator rules ===\n";
    int seedData[] = {1};
    MutableArraySequence<int> seed(seedData, 1);
    RecurrentRule<int> rule(nextNatural);
    check(rule.Generate(1, &seed) == 2, "RecurrentRule produces next item from materialized prefix");
    CHECK_THROW(RecurrentRule<int>(nullptr), InvalidArgument, "RecurrentRule rejects null rule");

    LazySequence<int> finite(nextNatural, &seed, 4);
    check(finite.GetLength().IsFinite(), "finite recurrent sequence has finite length");
    check(finite.Get(3) == 4, "finite recurrent sequence generates requested prefix");
    CHECK_THROW(finite.Get(4), IndexOutOfRange, "finite recurrent sequence rejects out-of-range index");
}

static void testLazyFinite() {
    std::cout << "\n=== LazySequence finite ===\n";
    int data[] = {1, 2, 3};
    LazySequence<int> seq(data, 3);
    check(seq.GetLength().IsFinite(), "array-based lazy sequence is finite");
    check(seq.GetLength().Value() == 3, "finite length is 3");
    check(seq.GetFirst() == 1, "GetFirst returns first item");
    check(seq.GetLast() == 3, "GetLast returns last item");
    check(seq.Get(1) == 2, "Get returns item by index");
    CHECK_THROW(seq.Get(3), IndexOutOfRange, "Get out-of-range throws");

    LazySequence<int>* appended = seq.Append(4);
    check(appended->GetLength().Value() == 4, "Append creates sequence with larger length");
    check(appended->GetLast() == 4, "Append places item at end");
    delete appended;

    LazySequence<int>* prepended = seq.Prepend(0);
    check(prepended->GetFirst() == 0, "Prepend places item at start");
    delete prepended;

    LazySequence<int>* inserted = seq.InsertAt(9, 1);
    check(inserted->Get(1) == 9, "InsertAt inserts item at index");
    delete inserted;

    LazySequence<int>* sub = seq.GetSubsequence(1, 2);
    check(sub->GetLength().Value() == 2, "GetSubsequence length is correct");
    check(sub->GetFirst() == 2, "GetSubsequence first item is correct");
    delete sub;
}

static void testLazyInfinite() {
    std::cout << "\n=== LazySequence infinite ===\n";
    int seedData[] = {1};
    MutableArraySequence<int> seed(seedData, 1);
    LazySequence<int> naturals(nextNatural, &seed);
    check(naturals.GetLength().IsInfinite(), "generator-based sequence is infinite");
    check(naturals.GetMaterializedCount() == 1, "only seed is materialized initially");
    check(naturals.Get(0) == 1, "first generated sequence item");
    check(naturals.Get(5) == 6, "Get materializes items up to requested index");
    check(naturals.GetMaterializedCount() == 6, "materialized count increased lazily");
    CHECK_THROW(naturals.GetLast(), InvalidArgument, "GetLast on infinite sequence throws");

    int fibSeedData[] = {1, 1};
    MutableArraySequence<int> fibSeed(fibSeedData, 2);
    LazySequence<int> fib(nextFibonacci, &fibSeed);
    check(fib.Get(6) == 13, "fibonacci recurrent rule works");

    LazySequence<int>* prepended = naturals.Prepend(100);
    check(prepended->Get(0) == 100, "Prepend works for infinite sequence");
    check(prepended->Get(1) == 1, "Prepend shifts infinite sequence");
    delete prepended;

    LazySequence<int>* inserted = naturals.InsertAt(100, 2);
    check(inserted->Get(0) == 1, "InsertAt infinite keeps prefix");
    check(inserted->Get(2) == 100, "InsertAt infinite inserts at index");
    check(inserted->Get(3) == 3, "InsertAt infinite shifts tail");
    delete inserted;

    LazySequence<int>* appended = naturals.Append(100);
    check(appended->Get(10) == 11, "Append to infinite keeps finite indices from source");
    check(appended->GetLength().IsInfinite(), "Append to infinite remains infinite");
    delete appended;

    int finiteData[] = {7, 8};
    LazySequence<int> finite(finiteData, 2);
    LazySequence<int>* concat = finite.Concat(&naturals);
    check(concat->Get(0) == 7, "Concat finite + infinite keeps finite prefix");
    check(concat->Get(2) == 1, "Concat finite + infinite reads right side lazily");
    check(concat->GetLength().IsInfinite(), "Concat finite + infinite is infinite");
    delete concat;

    LazySequence<int>* mappedInfinite = naturals.Map<int>(squareInt);
    check(mappedInfinite->Get(4) == 25, "Map works lazily for infinite sequence");
    check(mappedInfinite->GetLength().IsInfinite(), "Map of infinite sequence remains infinite");
    delete mappedInfinite;
}

static void testLazyAlgorithms() {
    std::cout << "\n=== LazySequence algorithms ===\n";
    int data[] = {1, 2, 3, 4, 5};
    LazySequence<int> seq(data, 5);

    LazySequence<int>* mapped = seq.Map<int>(squareInt);
    check(mapped->Get(2) == 9, "Map applies function");
    delete mapped;

    LazySequence<int>* filtered = seq.Where(isEven, 5);
    check(filtered->GetLength().Value() == 2, "Where filters by predicate");
    check(filtered->Get(1) == 4, "Where keeps matching order");
    delete filtered;

    int sum = seq.Reduce<int>(sumInt, 0, 5);
    check(sum == 15, "Reduce folds requested prefix");
}

static void testStreams() {
    std::cout << "\n=== Streams ===\n";
    int data[] = {10, 20, 30};
    LazySequence<int> seq(data, 3);
    ReadOnlyStream<int> input(&seq);
    input.Open();
    check(!input.IsEndOfStream(), "stream is not at end initially");
    check(input.Read() == 10, "Read returns first item");
    check(input.GetPosition() == 1, "Read advances position");
    check(input.Seek(2) == 2, "Seek moves position");
    check(input.Read() == 30, "Read after Seek works");
    check(input.IsEndOfStream(), "stream reaches end");
    CHECK_THROW(input.Read(), IndexOutOfRange, "Read at end throws");
    input.Close();

    CHECK_THROW(input.Read(), InvalidArgument, "Read from closed stream throws");

    WriteOnlyStream<int> output;
    output.Open();
    check(output.Write(7) == 1, "Write returns next position");
    check(output.Write(8) == 2, "second Write advances position");
    check(output.Data()->GetLength() == 2, "written data is stored");
    output.Close();
    CHECK_THROW(output.Write(9), InvalidArgument, "Write to closed stream throws");
}

static void testBinaryHeap() {
    std::cout << "\n=== Binary heap ===\n";
    BinaryHeap<int> maxHeap(greaterInt);
    maxHeap.Insert(4);
    maxHeap.Insert(10);
    maxHeap.Insert(7);
    check(maxHeap.PeekTop() == 10, "max heap top is greatest item");
    check(maxHeap.GetSize() == 3, "max heap size after inserts");
    check(maxHeap.ExtractTop() == 10, "max heap extracts greatest item");
    check(maxHeap.PeekTop() == 7, "max heap restores order after extract");

    BinaryHeap<int> minHeap(lessInt);
    minHeap.Insert(4);
    minHeap.Insert(10);
    minHeap.Insert(7);
    check(minHeap.PeekTop() == 4, "min heap top is smallest item");
    check(minHeap.ExtractTop() == 4, "min heap extracts smallest item");
    check(!minHeap.IsEmpty(), "min heap is not empty after one extract");
    CHECK_THROW(BinaryHeap<int>(nullptr), InvalidArgument, "heap rejects null comparator");
}

static void testOnlineStats() {
    std::cout << "\n=== Online statistics ===\n";
    int data[] = {5, -1, 4, 10, 2};
    LazySequence<int> seq(data, 5);
    ReadOnlyStream<int> stream(&seq);
    stream.Open();

    OnlineStatsCollector<int> collector;
    Stats<int> stats = collector.Process(stream, 5);
    check(stats.count == 5, "stats count");
    check(stats.sum == 20, "stats sum");
    check(stats.min == -1, "stats min");
    check(stats.max == 10, "stats max");
    check(stats.mean == 4.0, "stats mean");
    stream.Close();
}

static void testRunningMedian() {
    std::cout << "\n=== Running median ===\n";
    int closedData[] = {1};
    LazySequence<int> closedSeq(closedData, 1);
    ReadOnlyStream<int> closedStream(&closedSeq);
    RunningMedian<int> closedMedian(&closedStream);
    CHECK_THROW(closedMedian.ProcessNext(), InvalidArgument, "median rejects closed stream");

    int data[] = {5, 1, 9, 2};
    LazySequence<int> seq(data, 4);
    ReadOnlyStream<int> stream(&seq);
    stream.Open();

    RunningMedian<int> median(&stream);
    CHECK_THROW(median.GetMedian(), InvalidArgument, "median before processing throws");
    median.ProcessNext();
    check(median.GetMedian() == 5.0, "median after one item");
    median.ProcessNext();
    check(median.GetMedian() == 3.0, "median after two items");
    median.ProcessNext();
    check(median.GetMedian() == 5.0, "median after three items");
    median.ProcessNext();
    check(median.GetMedian() == 3.5, "median after four items");
    check(median.GetCount() == 4, "median processed count");
    CHECK_THROW(median.ProcessNext(), IndexOutOfRange, "median at end of stream throws");
    stream.Close();
}

void runAllTests() {
    passed = 0;
    failed = 0;
    testCardinal();
    testGeneratorRules();
    testLazyFinite();
    testLazyInfinite();
    testLazyAlgorithms();
    testStreams();
    testBinaryHeap();
    testOnlineStats();
    testRunningMedian();
    std::cout << "\n--- Results: " << passed << " passed, " << failed << " failed ---\n";
}
