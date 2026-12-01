#pragma once
#include "paper.h"
#include "sort.h"

// Inputs must be ordered by paperComesBefore (including the ascending ID tie-break).
// On success, writes a new ordered list to result. Inputs are never modified.
// Duplicate IDs retain the earliest record in first, or otherwise in second.
// Returns false for invalid inputs/key, result aliasing an input, insufficient
// capacity or allocation failure. On failure result is unchanged.
bool mergeSortedPaperLists(const PaperList& first, const PaperList& second,
                          PaperList& result, SortKey key,
                          bool removeDuplicateId = false);
