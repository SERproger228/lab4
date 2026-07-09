#pragma once

#include "Stream.h"

template<class T>
ReadOnlyStream<T>::ReadOnlyStream(LazySequence<T>* source, bool takeOwnership)
    : source(source), ownsSource(takeOwnership), position(0), opened(false) {
    if (source == nullptr)
        throw InvalidArgument("ReadOnlyStream: source is null");
}

template<class T>
ReadOnlyStream<T>::ReadOnlyStream(Sequence<T>* source)
    : source(new LazySequence<T>(source)), ownsSource(true), position(0), opened(false) {
    if (source == nullptr)
        throw InvalidArgument("ReadOnlyStream: source is null");
}

template<class T>
ReadOnlyStream<T>::~ReadOnlyStream() {
    if (ownsSource)
        delete source;
}

template<class T>
void ReadOnlyStream<T>::Open() {
    opened = true;
}

template<class T>
void ReadOnlyStream<T>::Close() {
    opened = false;
}

template<class T>
bool ReadOnlyStream<T>::IsEndOfStream() const {
    Cardinal length = source->GetLength();
    return length.IsFinite() && position >= length.Value();
}

template<class T>
T ReadOnlyStream<T>::Read() {
    if (!opened)
        throw InvalidArgument("ReadOnlyStream: stream is closed");
    if (IsEndOfStream())
        throw IndexOutOfRange("ReadOnlyStream: end of stream");
    T item = source->Get(position);
    position += 1;
    return item;
}

template<class T>
int ReadOnlyStream<T>::GetPosition() const {
    return position;
}

template<class T>
bool ReadOnlyStream<T>::IsCanSeek() const {
    return true;
}

template<class T>
int ReadOnlyStream<T>::Seek(int index) {
    if (index < 0)
        throw IndexOutOfRange("ReadOnlyStream: seek index out of range");
    Cardinal length = source->GetLength();
    if (length.IsFinite() && index > length.Value())
        throw IndexOutOfRange("ReadOnlyStream: seek index out of range");
    position = index;
    return position;
}

template<class T>
bool ReadOnlyStream<T>::IsCanGoBack() const {
    return true;
}

template<class T>
WriteOnlyStream<T>::WriteOnlyStream()
    : destination(new MutableArraySequence<T>()), ownsDestination(true), position(0), opened(false) {}

template<class T>
WriteOnlyStream<T>::WriteOnlyStream(Sequence<T>* destination, bool takeOwnership)
    : destination(destination), ownsDestination(takeOwnership), position(0), opened(false) {
    if (destination == nullptr)
        throw InvalidArgument("WriteOnlyStream: destination is null");
    position = destination->GetLength();
}

template<class T>
WriteOnlyStream<T>::~WriteOnlyStream() {
    if (ownsDestination)
        delete destination;
}

template<class T>
void WriteOnlyStream<T>::Open() {
    opened = true;
}

template<class T>
void WriteOnlyStream<T>::Close() {
    opened = false;
}

template<class T>
int WriteOnlyStream<T>::Write(T item) {
    if (!opened)
        throw InvalidArgument("WriteOnlyStream: stream is closed");
    destination->Append(item);
    position += 1;
    return position;
}

template<class T>
int WriteOnlyStream<T>::GetPosition() const {
    return position;
}

template<class T>
const Sequence<T>* WriteOnlyStream<T>::Data() const {
    return destination;
}
