#include "sort_benchmark.h"

// Standalone C tests use this entry point while A's sort.cpp is unavailable.
void sortPapers(PaperList& list, SortKey key) {
    quickSortWithCount(list, key);
}
