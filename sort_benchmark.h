#pragma once

#include "sort.h"

#include <cstddef>

// Sort a valid PaperList in place and return the number of comparator calls.
std::size_t insertionSortWithCount(PaperList& list, SortKey key);
std::size_t quickSortWithCount(PaperList& list, SortKey key);
