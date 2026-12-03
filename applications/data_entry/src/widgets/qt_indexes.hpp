#pragma once

// Indexes and counts between Qt, which counts with int, and the standard types.

#include <QtTypes>
#include <cstddef>

// The index of a row, a column or an item. Safe, as one that exists is never negative.
inline std::size_t
ToIndex(int aQtIndex) {
	return static_cast<std::size_t>(aQtIndex);
}

// A number of entries. Safe, as there are never more than a person enters by hand.
inline int
ToQtCount(std::size_t aCount) {
	return static_cast<int>(aCount);
}
inline int
ToQtCount(qsizetype aCount) {
	return static_cast<int>(aCount);
}
