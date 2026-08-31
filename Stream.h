#pragma once
#include "LazySequence.h"

template<class T>
class ReadOnlyStream {
private:
    const Sequence<T>* sequenceSource;
    const LazySequence<T>* lazySource;
    bool ownsSource;
    int position;
    bool opened;

public:
    explicit ReadOnlyStream(const Sequence<T>* source, bool takeOwnership = false)
        : sequenceSource(source),
          lazySource(nullptr),
          ownsSource(takeOwnership),
          position(0),
          opened(false) {
        if (!source) {
            throw InvalidArgument("ReadOnlyStream source is null");
        }
    }

    explicit ReadOnlyStream(const LazySequence<T>* source, bool takeOwnership = false)
        : sequenceSource(nullptr),
          lazySource(source),
          ownsSource(takeOwnership),
          position(0),
          opened(false) {
        if (!source) {
            throw InvalidArgument("ReadOnlyStream source is null");
        }
    }

    ~ReadOnlyStream() {
        if (!ownsSource) {
            return;
        }
        if (lazySource) {
            delete lazySource;
        } else {
            delete sequenceSource;
        }
    }

    void Open() { opened = true; }
    void Close() { opened = false; }

    bool IsEndOfStream() const {
        if (lazySource) {
            if (!lazySource->HasFiniteLength()) {
                return false;
            }
            return position >= lazySource->GetLength();
        }
        return position >= sequenceSource->GetLength();
    }

    T Read() {
        if (!opened) {
            throw InvalidArgument("ReadOnlyStream is closed");
        }
        if (IsEndOfStream()) {
            throw EndOfStream("ReadOnlyStream reached end");
        }
        if (lazySource) {
            T result = lazySource->Get(position);
            position++;
            return result;
        }
        try {
            T result = sequenceSource->Get(position);
            position++;
            return result;
        } catch (const IndexOutOfRange&) {
            throw EndOfStream("ReadOnlyStream reached end");
        }
    }

    int GetPosition() const { return position; }
    bool IsCanSeek() const { return true; }
    bool IsCanGoBack() const { return true; }

    int Seek(int index) {
        if (index < 0) {
            throw IndexOutOfRange("ReadOnlyStream::Seek negative index");
        }
        if (lazySource) {
            if (lazySource->HasFiniteLength()
                && index > lazySource->GetLength()) {
                throw IndexOutOfRange("ReadOnlyStream::Seek index is out of range");
            }
            position = index;
            return position;
        }
        if (index > sequenceSource->GetLength()) {
            throw IndexOutOfRange("ReadOnlyStream::Seek index is out of range");
        }
        position = index;
        return position;
    }
};

template<class T>
class WriteOnlyStream {
private:
    Sequence<T>* destination;
    bool ownsDestination;
    int position;
    bool opened;

    void ReplaceDestination(Sequence<T>* next) {
        if (next != destination) {
            if (ownsDestination) {
                delete destination;
            }
            destination = next;
            ownsDestination = true;
        }
    }

public:
    WriteOnlyStream()
        : destination(new MutableArraySequence<T>()),
          ownsDestination(true),
          position(0),
          opened(false) {}

    explicit WriteOnlyStream(Sequence<T>* destination, bool takeOwnership = false)
        : destination(destination),
          ownsDestination(takeOwnership),
          position(0),
          opened(false) {
        if (!destination) {
            throw InvalidArgument("WriteOnlyStream destination is null");
        }
    }

    ~WriteOnlyStream() {
        if (ownsDestination) {
            delete destination;
        }
    }

    void Open() { opened = true; }
    void Close() { opened = false; }
    int GetPosition() const { return position; }

    int Write(const T& item) {
        if (!opened) {
            throw InvalidArgument("WriteOnlyStream is closed");
        }
        ReplaceDestination(destination->Append(item));
        position++;
        return position;
    }

    const Sequence<T>* Data() const { return destination; }
};
