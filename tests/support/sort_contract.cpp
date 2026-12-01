// Test-only substitute for A's not-yet-submitted sort.cpp. Do not link into
// the formal application or together with A's comparator implementation.
#include "sort.h"
#include <cstring>

bool paperComesBefore(const Paper& a, const Paper& b, SortKey key) {
    if (key == SortKey::YearDesc && a.year != b.year) return a.year > b.year;
    if (key == SortKey::CitationsDesc && a.citations != b.citations)
        return a.citations > b.citations;
    if (key == SortKey::TitleAsc) {
        const int cmp = std::strcmp(a.title, b.title);
        if (cmp != 0) return cmp < 0;
    }
    return a.id < b.id;
}
