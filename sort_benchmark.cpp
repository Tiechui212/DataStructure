#include "sort_benchmark.h"

#include <utility>

namespace {

#ifdef STAGE3_COUNT_TEAM_SORT
std::size_t teamComparisons = 0;
#else
void quickSort(Paper* papers, int first, int last, SortKey key, std::size_t& comparisons) {
    while (first < last) {
        const int middle = first + (last - first) / 2;
        std::swap(papers[middle], papers[last]);
        int pivot = first;
        for (int index = first; index < last; ++index) {
            ++comparisons;
            if (paperComesBefore(papers[index], papers[last], key)) {
                std::swap(papers[index], papers[pivot++]);
            }
        }
        std::swap(papers[pivot], papers[last]);

        // Recurse on the smaller partition to bound the call stack.
        if (pivot - first < last - pivot) {
            quickSort(papers, first, pivot - 1, key, comparisons);
            first = pivot + 1;
        } else {
            quickSort(papers, pivot + 1, last, key, comparisons);
            last = pivot - 1;
        }
    }
}
#endif

}  // namespace

#ifdef STAGE3_COUNT_TEAM_SORT
// Only A's translation unit is built with GCC function instrumentation.
extern "C" void __cyg_profile_func_enter(void* function, void*) {
    if (function == reinterpret_cast<void*>(&paperComesBefore)) ++teamComparisons;
}

extern "C" void __cyg_profile_func_exit(void*, void*) {}
#endif

std::size_t insertionSortWithCount(PaperList& list, SortKey key) {
    std::size_t comparisons = 0;
    for (int index = 1; index < list.length; ++index) {
        const Paper current = list.data[index];
        int position = index;
        while (position > 0) {
            ++comparisons;
            if (!paperComesBefore(current, list.data[position - 1], key)) break;
            list.data[position] = list.data[position - 1];
            --position;
        }
        list.data[position] = current;
    }
    return comparisons;
}

std::size_t quickSortWithCount(PaperList& list, SortKey key) {
#ifdef STAGE3_COUNT_TEAM_SORT
    teamComparisons = 0;
    sortPapers(list, key);
    return teamComparisons;
#else
    std::size_t comparisons = 0;
    quickSort(list.data, 0, list.length - 1, key, comparisons);
    return comparisons;
#endif
}
