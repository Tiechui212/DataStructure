#include "merge.h"

#include <cstring>
#include <memory>
#include <new>
#include <unordered_set>

namespace {
bool validKey(SortKey key) {
    return key == SortKey::YearDesc || key == SortKey::CitationsDesc ||
           key == SortKey::TitleAsc;
}

bool validSortedList(const PaperList& list, SortKey key) {
    if (list.length < 0 || list.length > MAX_PAPERS) return false;
    // Validate strings before invoking a comparator which may use strcmp.
    for (int i = 0; i < list.length; ++i) {
        if (!std::memchr(list.data[i].title, '\0', sizeof list.data[i].title))
            return false;
    }
    for (int i = 1; i < list.length; ++i) {
        if (paperComesBefore(list.data[i], list.data[i - 1], key)) return false;
    }
    return true;
}
} // namespace

bool mergeSortedPaperLists(const PaperList& first, const PaperList& second,
                          PaperList& result, SortKey key, bool removeDuplicateId) {
    if (&result == &first || &result == &second || !validKey(key)) return false;
    if (!validSortedList(first, key) || !validSortedList(second, key)) return false;
    if (!removeDuplicateId && first.length + second.length > MAX_PAPERS)
        return false;

    try {
        // Build on the heap and commit only after every check succeeds.
        std::unique_ptr<PaperList> merged(new PaperList);
        std::unordered_set<int> firstIds;
        std::unordered_set<int> emittedIds;
        if (removeDuplicateId) {
            firstIds.reserve(first.length);
            emittedIds.reserve(MAX_PAPERS);
            for (int i = 0; i < first.length; ++i) firstIds.insert(first.data[i].id);
        }

        int i = 0, j = 0;
        while (i < first.length || j < second.length) {
            // Prefer first on an exact comparator tie.
            const bool takeFirst = j == second.length ||
                (i < first.length &&
                 !paperComesBefore(second.data[j], first.data[i], key));
            const Paper& candidate = takeFirst ? first.data[i++] : second.data[j++];
            if (removeDuplicateId) {
                // A conflicting second record may sort BEFORE its first-list
                // counterpart. Skip it even if that counterpart is not emitted yet.
                if (!takeFirst && firstIds.count(candidate.id)) continue;
                if (!emittedIds.insert(candidate.id).second) continue;
            }
            if (merged->length == MAX_PAPERS) return false;
            merged->data[merged->length++] = candidate;
        }

        for (int k = 0; k < merged->length; ++k) result.data[k] = merged->data[k];
        result.length = merged->length;
        return true;
    } catch (const std::bad_alloc&) {
        return false;
    }
}
