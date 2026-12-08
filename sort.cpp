#include "sort.h"

#include <cstring>
#include <utility>

namespace {

bool isValidSortKey(SortKey key) {
    return key == SortKey::YearDesc || key == SortKey::CitationsDesc ||
           key == SortKey::TitleAsc;
}

void quickSort(Paper* data, int left, int right, SortKey key) {
    while (left < right) {
        int i = left;
        int j = right;
        const Paper pivot = data[left + (right - left) / 2];

        while (i <= j) {
            while (paperComesBefore(data[i], pivot, key)) {
                ++i;
            }
            while (paperComesBefore(pivot, data[j], key)) {
                --j;
            }
            if (i <= j) {
                if (i != j) {
                    std::swap(data[i], data[j]);
                }
                ++i;
                --j;
            }
        }

        if (j - left < right - i) {
            if (left < j) {
                quickSort(data, left, j, key);
            }
            left = i;
        } else {
            if (i < right) {
                quickSort(data, i, right, key);
            }
            right = j;
        }
    }
}

}

bool paperComesBefore(const Paper& a, const Paper& b, SortKey key) {
    if (key == SortKey::YearDesc && a.year != b.year) {
        return a.year > b.year;
    }
    if (key == SortKey::CitationsDesc && a.citations != b.citations) {
        return a.citations > b.citations;
    }
    if (key == SortKey::TitleAsc) {
        const int titleOrder = std::strcmp(a.title, b.title);
        if (titleOrder != 0) {
            return titleOrder < 0;
        }
    }
    if (!isValidSortKey(key)) {
        return false;
    }
    return a.id < b.id;
}

void sortPapers(PaperList& list, SortKey key) {
    if (!isValidSortKey(key) || list.length <= 1 || list.length > MAX_PAPERS) {
        return;
    }
    quickSort(list.data, 0, list.length - 1, key);
}
