#pragma once
#include "exceptions.h"

class Ordinal {
private:
    int omega;
    int finite;

    static void CheckPart(int value, const char* message) {
        if (value < 0) {
            throw InvalidArgument(message);
        }
    }

public:
    Ordinal() : omega(0), finite(0) {}

    explicit Ordinal(int finitePart)
        : omega(0), finite(finitePart) {
        CheckPart(finitePart, "Ordinal finite part cannot be negative");
    }

    Ordinal(int omegaCoefficient, int finitePart)
        : omega(omegaCoefficient), finite(finitePart) {
        CheckPart(omegaCoefficient, "Ordinal omega coefficient cannot be negative");
        CheckPart(finitePart, "Ordinal finite part cannot be negative");
    }

    static Ordinal Zero() { return Ordinal(0); }
    static Ordinal Number(int n) { return Ordinal(n); }
    static Ordinal Omega() { return Ordinal(1, 0); }
    static Ordinal From(int omegaCoefficient, int finitePart) {
        return Ordinal(omegaCoefficient, finitePart);
    }

    bool IsFinite() const { return omega == 0; }
    bool IsZero() const { return IsFinite() && finite == 0; }
    int GetOmega() const { return omega; }
    int GetFinite() const { return finite; }

    bool operator==(const Ordinal& other) const {
        return omega == other.omega
            && finite == other.finite;
    }

    bool operator!=(const Ordinal& other) const { return !(*this == other); }

    bool operator<(const Ordinal& other) const {
        if (omega != other.omega) {
            return omega < other.omega;
        }
        return finite < other.finite;
    }

    bool operator<=(const Ordinal& other) const { return *this < other || *this == other; }
    bool operator>(const Ordinal& other) const { return other < *this; }
    bool operator>=(const Ordinal& other) const { return other <= *this; }

    Ordinal operator+(const Ordinal& other) const {
        if (other.omega == 0) {
            return Ordinal::From(omega, finite + other.finite);
        }
        return Ordinal::From(omega + other.omega, other.finite);
    }

    Ordinal operator-(const Ordinal& other) const {
        if (other.IsZero()) {
            return *this;
        }
        if (*this == other) {
            return Ordinal::Zero();
        }
        if (IsFinite() && other.IsFinite()) {
            if (finite < other.finite) {
                throw LogicError("Ordinal subtraction would be negative");
            }
            return Ordinal::Number(finite - other.finite);
        }
        throw LogicError("Ordinal subtraction is unsupported for this transfinite case");
    }
};

class OrdinalAlgebra {
public:
    static Ordinal Add(const Ordinal& a, const Ordinal& b) { return a + b; }
    static Ordinal Subtract(const Ordinal& a, const Ordinal& b) { return a - b; }
    static Ordinal Infimum(const Ordinal& a, const Ordinal& b) { return a < b ? a : b; }
    static Ordinal Supremum(const Ordinal& a, const Ordinal& b) { return a < b ? b : a; }
};
