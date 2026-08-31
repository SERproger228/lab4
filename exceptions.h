#pragma once
#include <stdexcept>
#include <string>

class IndexOutOfRange : public std::out_of_range {
public:
    explicit IndexOutOfRange(const std::string& msg = "Index out of range")
        : std::out_of_range(msg) {}
};

class InvalidArgument : public std::invalid_argument {
public:
    explicit InvalidArgument(const std::string& msg = "Invalid argument")
        : std::invalid_argument(msg) {}
};

class EndOfStream : public std::runtime_error {
public:
    explicit EndOfStream(const std::string& msg = "End of stream")
        : std::runtime_error(msg) {}
};

class LogicError : public std::logic_error {
public:
    explicit LogicError(const std::string& msg = "Logic error")
        : std::logic_error(msg) {}
};
