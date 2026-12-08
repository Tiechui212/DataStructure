#include "loader.h"
#include "paper.h"
#include "sort.h"

#include <algorithm>
#include <cstring>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

void require(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

Paper makePaper(int id, int year, int citations, const char* title) {
    Paper paper;
    paper.id = id;
    paper.year = year;
    paper.citations = citations;
    std::strncpy(paper.title, title, sizeof(paper.title) - 1);
    return paper;
}

bool comesBeforeOracle(const Paper& a, const Paper& b, SortKey key) {
    if (key == SortKey::YearDesc && a.year != b.year) {
        return a.year > b.year;
    }
    if (key == SortKey::CitationsDesc && a.citations != b.citations) {
        return a.citations > b.citations;
    }
    if (key == SortKey::TitleAsc) {
        const int result = std::strcmp(a.title, b.title);
        if (result != 0) {
            return result < 0;
        }
    }
    return a.id < b.id;
}

void verifyOrdered(const PaperList& list, SortKey key) {
    for (int i = 1; i < list.length; ++i) {
        require(!comesBeforeOracle(list.data[i], list.data[i - 1], key),
                "order check failed");
    }
}

std::vector<int> sortedIds(const PaperList& list) {
    std::vector<int> ids;
    for (int i = 0; i < list.length; ++i) {
        ids.push_back(list.data[i].id);
    }
    std::sort(ids.begin(), ids.end());
    return ids;
}

void runCase(const std::string& name, void (*test)(), int& passed) {
    test();
    ++passed;
    std::cout << "PASS " << name << '\n';
}

void testComparator() {
    Paper a = makePaper(2, 2024, 10, "Beta");
    Paper b = makePaper(1, 2023, 20, "Alpha");
    require(paperComesBefore(a, b, SortKey::YearDesc), "year comparator failed");
    require(paperComesBefore(b, a, SortKey::CitationsDesc),
            "citations comparator failed");
    require(paperComesBefore(b, a, SortKey::TitleAsc), "title comparator failed");
    a.year = b.year;
    a.citations = b.citations;
    std::strcpy(a.title, b.title);
    require(paperComesBefore(b, a, SortKey::YearDesc), "ID tie-break failed");
    require(!paperComesBefore(a, b, static_cast<SortKey>(99)),
            "invalid key comparator failed");
}

void testEmpty() {
    std::unique_ptr<PaperList> list(new PaperList);
    for (SortKey key : {SortKey::YearDesc, SortKey::CitationsDesc, SortKey::TitleAsc}) {
        sortPapers(*list, key);
        require(list->length == 0, "empty list changed");
    }
}

void testSingle() {
    std::unique_ptr<PaperList> list(new PaperList);
    list->length = 1;
    list->data[0] = makePaper(7, 2026, 30, "Only");
    for (SortKey key : {SortKey::YearDesc, SortKey::CitationsDesc, SortKey::TitleAsc}) {
        sortPapers(*list, key);
        require(list->length == 1 && list->data[0].id == 7, "single item changed");
    }
}

void testReverseOrder() {
    std::unique_ptr<PaperList> list(new PaperList);
    list->length = 6;
    for (int i = 0; i < list->length; ++i) {
        const std::string title(1, static_cast<char>('F' - i));
        list->data[i] = makePaper(i + 1, 2020 + i, 10 + i, title.c_str());
    }
    sortPapers(*list, SortKey::YearDesc);
    verifyOrdered(*list, SortKey::YearDesc);
    require(list->data[0].year == 2025 && list->data[5].year == 2020,
            "reverse order sort failed");
}

void testEqualKeys() {
    for (SortKey key : {SortKey::YearDesc, SortKey::CitationsDesc, SortKey::TitleAsc}) {
        std::unique_ptr<PaperList> list(new PaperList);
        const int ids[] = {9, 2, 7, 1, 5};
        list->length = 5;
        for (int i = 0; i < list->length; ++i) {
            list->data[i] = makePaper(ids[i], 2024, 88, "Same");
        }
        sortPapers(*list, key);
        for (int i = 1; i < list->length; ++i) {
            require(list->data[i - 1].id < list->data[i].id,
                    "equal-key ID order failed");
        }
    }
}

void testMaximumSize() {
    std::unique_ptr<PaperList> list(new PaperList);
    list->length = MAX_PAPERS;
    for (int i = 0; i < MAX_PAPERS; ++i) {
        list->data[i] = makePaper(MAX_PAPERS - i, 2024, 88, "Same");
    }
    sortPapers(*list, SortKey::YearDesc);
    verifyOrdered(*list, SortKey::YearDesc);
    require(list->data[0].id == 1 && list->data[MAX_PAPERS - 1].id == MAX_PAPERS,
            "maximum-size sort failed");
}

void testInvalidInput() {
    std::unique_ptr<PaperList> list(new PaperList);
    list->length = 3;
    list->data[0] = makePaper(3, 2021, 1, "C");
    list->data[1] = makePaper(2, 2022, 2, "B");
    list->data[2] = makePaper(1, 2023, 3, "A");
    const std::vector<int> before = sortedIds(*list);
    sortPapers(*list, static_cast<SortKey>(99));
    require(sortedIds(*list) == before, "invalid key changed data");
    list->length = -1;
    sortPapers(*list, SortKey::YearDesc);
    require(list->length == -1, "negative length changed");
    list->length = MAX_PAPERS + 1;
    sortPapers(*list, SortKey::YearDesc);
    require(list->length == MAX_PAPERS + 1, "oversized length changed");
}

std::string dataPath;

void testRealData() {
    require(loadPapers(dataPath), "real data load failed");
    require(g_papers.length == 50, "real data count is not 50");
    std::unique_ptr<PaperList> original(new PaperList);
    *original = g_papers;
    const std::vector<int> originalIds = sortedIds(*original);
    for (SortKey key : {SortKey::YearDesc, SortKey::CitationsDesc, SortKey::TitleAsc}) {
        std::unique_ptr<PaperList> list(new PaperList);
        *list = *original;
        sortPapers(*list, key);
        require(list->length == 50, "real data length changed");
        require(sortedIds(*list) == originalIds, "real data IDs changed");
        verifyOrdered(*list, key);
    }
}

}

int main(int argc, char* argv[]) {
    try {
        require(argc == 2, "usage: a_sort_test <papers.txt>");
        dataPath = argv[1];
        int passed = 0;
        runCase("comparator", testComparator, passed);
        runCase("empty list", testEmpty, passed);
        runCase("single paper", testSingle, passed);
        runCase("reverse order", testReverseOrder, passed);
        runCase("equal primary keys", testEqualKeys, passed);
        runCase("maximum size", testMaximumSize, passed);
        runCase("invalid inputs", testInvalidInput, passed);
        runCase("50 real papers", testRealData, passed);
        std::cout << "SUMMARY " << passed << " passed, 0 failed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL " << error.what() << '\n';
        return 1;
    }
}
