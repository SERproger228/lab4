# LAB4 Implementation Notes

## Current Model

`LazySequence<T>` is a separate ADT. It intentionally does not inherit from
`Sequence<T>`.

Each `LazySequence<T>` stores:

- `materialized`: cached finite-index values already computed;
- `generator`: optional `IGenerator<T>*` for lazy values;
- `length`: exact `Ordinal` sequence length.

Every lazy sequence always has an exact ordinal length. The length can be
finite, `omega`, `omega + n`, or `k * omega + n`, but the object never carries a
placeholder size.

## Generators

`IGenerator<T>` provides:

- `GetNext()` - returns the next sequential item and advances generator state;
- `HasNext()` - cheap metadata/state check that does not advance;
- `Clone()` - preserves the current generator state for lazy tree copies;
- `Get(Ordinal)` - optional direct structural access for transfinite positions.

`HasNext()` does not call source `Get`, does not materialize lazy sources, and
does not invoke user callbacks such as mappers.

Primitive generators are:

- `SequenceGenerator<T>`;
- `ArithmeticGenerator<T>`;
- `RecurrentGenerator<T>`.

Operation generators are:

- `TakeGenerator<T>`;
- `SkipGenerator<T>`;
- `MapGenerator<SourceT, TargetT>`;
- `PrependGenerator<T>`;
- `AppendGenerator<T>`;
- `InsertGenerator<T>`;
- `ConcatGenerator<T>`;
- `ZipGenerator<TFirst, TSecond>`.

Operation generators own nested `LazySequence` copies by value. A lazy sequence
copy clones its nested generator tree, so derived sequences stay independent of
the source object's lifetime.

## Lazy Evaluation

`Get(int)` materializes only the missing finite-index prefix needed for the
requested index. Already cached values are reused.

For finite lengths, bounds are checked before asking the generator for another
item. For transfinite lengths, ordinary `int` indexes address the finite prefix
before the first virtual omega boundary.

`Get(Ordinal)` delegates finite ordinals to `Get(int)`. Non-finite ordinals are
routed through `OrdinalIndexing` and the generator's structural `Get(Ordinal)`
implementation.

## Operation Semantics

- `Arithmetic` and recurrent generation are lazy.
- `Get` is lazy and memoized.
- `Map` is lazy.
- `Take` is lazy.
- `Skip` is lazy.
- `Append` is lazy.
- `Prepend` is lazy.
- `InsertAt` is lazy.
- `Concat` is lazy.
- `Zip` is lazy.
- `Where` is eager and finite-only.
- `Reduce` is eager and finite-only.

`Where` is the only operation here whose result size cannot be derived from the
source size without evaluating the predicate. To keep every lazy sequence length
exact, `Where` accepts only finite sources, traverses the whole source
immediately, applies the predicate, and returns a fully materialized finite
result.

## Ordinal Behavior

The ordinal model is limited to values of the form `omega * k + n`.

Virtual omega boundaries are not elements. For example, a sequence of length
`omega` accepts finite indexes but rejects `omega` itself. A sequence of length
`omega + 2` can expose its finite tail at `omega + 1` and `omega + 2`.

Transfinite routing is handled by `OrdinalIndexing`:

- `IsElementIndexInsideLength`;
- `TryTranslateAfterPrefix`.

## Streams

`ReadOnlyStream<T>` has separate source paths:

- ordinary `Sequence<T>`;
- `LazySequence<T>`.

For lazy sources, end-of-stream checks use only exact finite length metadata. If
the lazy source has transfinite length, a finite-position stream never reaches a
known end.

`Read()` checks the end before reading. If a lazy mapper or generator callback
throws, the exception is propagated and the stream position is not advanced.

`WriteOnlyStream<T>` remains `Sequence<T>*` based and appends through the old
sequence interface.

## Unsupported Cases

The implementation intentionally rejects:

- `Where` over infinite or transfinite lazy sources;
- `GetLast()` for transfinite length with no finite tail;
- ordinal values outside the supported `omega * k + n` model;
- unsupported transfinite subtraction;
- `Reduce` over infinite or transfinite lazy sources.

## Verification

Current verification command set:

```bash
make clean
make
./lab4 --test

g++ -std=c++17 -Wall -Wextra -Wpedantic \
    -fsyntax-only -x c++ \
    -include LazySequence.h /dev/null

g++ -std=c++17 -Wall -Wextra -Wpedantic \
    -fsyntax-only -x c++ \
    -include Stream.h /dev/null

g++ -std=c++17 -Wall -Wextra -Wpedantic \
    -fsyntax-only -x c++ \
    -include Generators.h /dev/null

g++ -std=c++17 -Wall -Wextra -Wpedantic \
    -fsanitize=address,undefined \
    -fno-omit-frame-pointer -g \
    -o lab4_san main.cpp tests.cpp

ASAN_OPTIONS=detect_leaks=1 ./lab4_san --test
```
