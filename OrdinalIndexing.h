#pragma once
#include "Ordinal.h"

class OrdinalIndexing {
public:
    static bool IsElementIndexInsideLength(const Ordinal& index,
                                           const Ordinal& length) {
        if (length.IsFinite()) {
            return index.IsFinite() && index.GetFinite() < length.GetFinite();
        }
        if (index.IsFinite()) {
            return true;
        }
        if (index.GetFinite() == 0) {
            return false;
        }
        if (index.GetOmega() < length.GetOmega()) {
            return true;
        }
        if (index.GetOmega() == length.GetOmega()) {
            return length.GetFinite() > 0
                && index.GetFinite() >= 1
                && index.GetFinite() <= length.GetFinite();
        }
        return false;
    }

    static bool TryTranslateAfterPrefix(const Ordinal& prefixLength,
                                        const Ordinal& globalIndex,
                                        Ordinal& localIndex) {
        if (prefixLength.IsFinite()) {
            if (globalIndex.IsFinite()) {
                if (globalIndex.GetFinite() < prefixLength.GetFinite()) {
                    return false;
                }
                localIndex = Ordinal::Number(globalIndex.GetFinite()
                                             - prefixLength.GetFinite());
                return true;
            }
            localIndex = globalIndex;
            return true;
        }
        if (globalIndex.IsFinite()) {
            return false;
        }
        if (globalIndex.GetOmega() < prefixLength.GetOmega()) {
            return false;
        }
        if (globalIndex.GetOmega() == prefixLength.GetOmega()) {
            if (globalIndex.GetFinite() <= prefixLength.GetFinite()) {
                return false;
            }
            localIndex = Ordinal::Number(globalIndex.GetFinite()
                                         - prefixLength.GetFinite()
                                         - 1);
            return true;
        }
        localIndex = Ordinal::From(globalIndex.GetOmega()
                                   - prefixLength.GetOmega(),
                                   globalIndex.GetFinite());
        return true;
    }
};
