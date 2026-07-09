#pragma once

#include "LazySequence.h"

template<class T>
class ReadOnlyStream {
private:
    LazySequence<T>* source;
    bool ownsSource;
    int position;
    bool opened;

public:
    explicit ReadOnlyStream(LazySequence<T>* source, bool takeOwnership = false);
    explicit ReadOnlyStream(Sequence<T>* source);
    ReadOnlyStream(const ReadOnlyStream<T>& other) = delete;
    ReadOnlyStream<T>& operator=(const ReadOnlyStream<T>& other) = delete;
    ~ReadOnlyStream();

    void Open();
    void Close();
    bool IsEndOfStream() const;
    T Read();
    int GetPosition() const;
    bool IsCanSeek() const;
    int Seek(int index);
    bool IsCanGoBack() const;
};

template<class T>
class WriteOnlyStream {
private:
    Sequence<T>* destination;
    bool ownsDestination;
    int position;
    bool opened;

public:
    WriteOnlyStream();
    explicit WriteOnlyStream(Sequence<T>* destination, bool takeOwnership = false);
    WriteOnlyStream(const WriteOnlyStream<T>& other) = delete;
    WriteOnlyStream<T>& operator=(const WriteOnlyStream<T>& other) = delete;
    ~WriteOnlyStream();

    void Open();
    void Close();
    int Write(T item);
    int GetPosition() const;
    const Sequence<T>* Data() const;
};

#include "Stream.tpp"
