#include "bst.h"
#include "hash.h"
#include "loader.h"
#include "merge.h"
#include "search_service.h"
#include "sort.h"
#include "sort_benchmark.h"

#include <algorithm>
#include <cstring>
#include <iostream>
#include <iterator>
#include <memory>
#include <random>
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <vector>

namespace {

const SortKey keys[] = {SortKey::YearDesc, SortKey::CitationsDesc, SortKey::TitleAsc};
const char* const keyNames[] = {"year", "citations", "title"};

class TestRunner {
public:
    template <typename Test>
    void run(const std::string& name, Test test) {
        try {
            test();
            ++passed;
            std::cout << "PASS " << name << '\n';
        } catch (const std::exception& error) {
            ++failed;
            std::cout << "FAIL " << name << ": " << error.what() << '\n';
        }
    }

    int finish() const {
        std::cout << "STAGE3 TESTS: " << passed << " passed, " << failed << " failed\n";
        return failed == 0 ? 0 : 1;
    }

private:
    int passed = 0;
    int failed = 0;
};

void require(bool condition, const std::string& message) {
    if (!condition) throw std::runtime_error(message);
}

Paper makePaper(int id, int year, int citations, const char* title) {
    Paper paper;
    paper.id = id;
    paper.year = year;
    paper.citations = citations;
    std::strcpy(paper.title, title);
    std::strcpy(paper.authors, "Test author");
    std::strcpy(paper.keywords[2], "sample");
    paper.keywordCount = 1;
    std::strcpy(paper.abstractSnippet, "Test abstract");
    return paper;
}

bool samePaper(const Paper& left, const Paper& right) {
    return left.id == right.id && left.year == right.year &&
        left.citations == right.citations && left.keywordCount == right.keywordCount &&
        std::memcmp(left.title, right.title, sizeof left.title) == 0 &&
        std::memcmp(left.authors, right.authors, sizeof left.authors) == 0 &&
        std::memcmp(left.keywords, right.keywords, sizeof left.keywords) == 0 &&
        std::memcmp(left.abstractSnippet, right.abstractSnippet, sizeof left.abstractSnippet) == 0;
}

// Check the requirements independently of the comparator used by both modules.
bool expectedBefore(const Paper& left, const Paper& right, SortKey key) {
    switch (key) {
    case SortKey::YearDesc:
        if (left.year != right.year) return left.year > right.year;
        break;
    case SortKey::CitationsDesc:
        if (left.citations != right.citations) return left.citations > right.citations;
        break;
    case SortKey::TitleAsc:
        const int order = std::strcmp(left.title, right.title);
        if (order != 0) return order < 0;
        break;
    }
    return left.id < right.id;
}

std::vector<Paper> records(const PaperList& list) {
    return {list.data, list.data + list.length};
}

void requireRecords(const PaperList& actual, const std::vector<Paper>& expected) {
    require(actual.length == static_cast<int>(expected.size()), "unexpected record count");
    for (int index = 0; index < actual.length; ++index) {
        require(samePaper(actual.data[index], expected[index]),
                "unexpected record at index " + std::to_string(index));
    }
}

void orderExpected(std::vector<Paper>& papers, SortKey key) {
    std::stable_sort(papers.begin(), papers.end(), [key](const Paper& left, const Paper& right) {
        return expectedBefore(left, right, key);
    });
}

void checkMerge(PaperList& first, PaperList& second, PaperList& result,
                SortKey key, bool deduplicate) {
    sortPapers(first, key);
    sortPapers(second, key);
    const auto originalFirst = records(first);
    const auto originalSecond = records(second);
    const auto originalResult = records(result);
    std::unordered_set<int> ids;
    std::vector<Paper> expected;
    for (const auto* papers : {&originalFirst, &originalSecond}) {
        for (const auto& paper : *papers) {
            if (!deduplicate || ids.insert(paper.id).second) expected.push_back(paper);
        }
    }
    orderExpected(expected, key);
    const bool fits = expected.size() <= MAX_PAPERS;
    require(mergeSortedPaperLists(first, second, result, key, deduplicate) == fits,
            "unexpected merge return value");
    requireRecords(result, fits ? expected : originalResult);
    requireRecords(first, originalFirst);
    requireRecords(second, originalSecond);
}

void checkIndexes(const PaperList& original, SortKey key) {
    g_papers = original;
    sortPapers(g_papers, key);
    rebuildSearchIndexes();
    std::unordered_set<std::string> indexedTitles;
    for (int index = 0; index < g_papers.length; ++index) {
        const Paper& paper = g_papers.data[index];
        require(searchHash(paper.id) == index, "stale ID index");
        if (indexedTitles.insert(paper.title).second) {
            require(searchBST(paper.title) == index, "stale title index");
        }
    }
}

void runBenchmarks() {
    constexpr unsigned int seed = 20261208;
    std::cout << "BENCHMARK seed=" << seed << '\n'
              << "key,pattern,n,quick_comparisons,insertion_comparisons\n";
    auto quick = std::make_unique<PaperList>();
    auto insertion = std::make_unique<PaperList>();
    for (int size : {10, 100, MAX_PAPERS}) {
        std::mt19937 random(seed);
        std::vector<Paper> randomInput;
        randomInput.reserve(size);
        for (int index = 0; index < size; ++index) {
            const int year = 1980 + static_cast<int>(random() % 46);
            const int citations = static_cast<int>(random() % 100);
            const std::string title = "Topic " + std::to_string(random() % 70);
            randomInput.push_back(makePaper(index + 1, year, citations, title.c_str()));
        }

        for (int keyIndex = 0; keyIndex < 3; ++keyIndex) {
            const SortKey key = keys[keyIndex];
            auto expected = randomInput;
            orderExpected(expected, key);
            auto nearlySorted = expected;
            for (int index = 0; index + 1 < size; index += 10) {
                std::swap(nearlySorted[index], nearlySorted[index + 1]);
            }
            const std::vector<Paper>* inputs[] = {&randomInput, &nearlySorted};
            const char* const patterns[] = {"random", "nearly_sorted"};
            for (int pattern = 0; pattern < 2; ++pattern) {
                const auto& input = *inputs[pattern];
                std::copy(input.begin(), input.end(), quick->data);
                std::copy(input.begin(), input.end(), insertion->data);
                quick->length = insertion->length = size;
                const auto quickCount = quickSortWithCount(*quick, key);
                const auto insertionCount = insertionSortWithCount(*insertion, key);
                require(quickCount > 0 && insertionCount > 0, "missing comparator count");
                requireRecords(*quick, expected);
                requireRecords(*insertion, expected);
                std::cout << keyNames[keyIndex] << ',' << patterns[pattern] << ',' << size
                          << ',' << quickCount << ',' << insertionCount << '\n';
            }
        }
    }
}

}  // namespace

int main(int argc, char** argv) {
    const char* input = argc > 1 ? argv[1] : "papers.txt";
    TestRunner tests;
    auto realPapers = std::make_unique<PaperList>();
    bool loaded = false;
    tests.run("load 50 real papers", [&] {
        require(loadPapers(input), "failed to open or parse data");
        require(g_papers.length == 50, "expected exactly 50 papers");
        *realPapers = g_papers;
        loaded = true;
    });

    auto first = std::make_unique<PaperList>();
    auto second = std::make_unique<PaperList>();
    auto result = std::make_unique<PaperList>();
    const Paper sample[] = {makePaper(3, 2022, 20, "Beta"), makePaper(1, 2022, 10, "Alpha"),
                            makePaper(4, 2023, 10, "Alpha"), makePaper(2, 2021, 30, "Gamma")};
    const int expectedIds[][4] = {{4, 1, 3, 2}, {2, 3, 1, 4}, {1, 4, 3, 2}};

    for (int keyIndex = 0; keyIndex < 3; ++keyIndex) {
        const SortKey key = keys[keyIndex];
        const std::string prefix = std::string(keyNames[keyIndex]) + " / ";

        tests.run(prefix + "sort direction and ID tie-break", [&] {
            std::copy(std::begin(sample), std::end(sample), first->data);
            first->length = 4;
            sortPapers(*first, key);
            require(first->length == 4, "sort changed length");
            for (int index = 0; index < first->length; ++index) {
                require(first->data[index].id == expectedIds[keyIndex][index], "unexpected ID order");
            }
        });
        tests.run(prefix + "empty and singleton sort", [&] {
            first->length = 0;
            sortPapers(*first, key);
            requireRecords(*first, {});
            first->data[0] = sample[0];
            first->length = 1;
            sortPapers(*first, key);
            requireRecords(*first, {sample[0]});
        });
        tests.run(prefix + "reverse input and record integrity", [&] {
            std::vector<Paper> expected(std::begin(sample), std::end(sample));
            orderExpected(expected, key);
            std::reverse_copy(expected.begin(), expected.end(), first->data);
            first->length = static_cast<int>(expected.size());
            sortPapers(*first, key);
            requireRecords(*first, expected);
        });
        if (loaded) {
            tests.run(prefix + "real-data integrity and index rebuild", [&] {
                auto expected = records(*realPapers);
                orderExpected(expected, key);
                checkIndexes(*realPapers, key);
                requireRecords(g_papers, expected);
            });
            tests.run(prefix + "merge both halves of the real data", [&] {
                first->length = second->length = 0;
                for (int index = 0; index < realPapers->length; ++index) {
                    PaperList& target = index % 2 == 0 ? *first : *second;
                    target.data[target.length++] = realPapers->data[index];
                }
                checkMerge(*first, *second, *result, key, false);
            });
        }
        tests.run(prefix + "empty merge in both input positions", [&] {
            first->length = second->length = 0;
            checkMerge(*first, *second, *result, key, false);
            second->data[0] = sample[0];
            second->length = 1;
            checkMerge(*first, *second, *result, key, false);
            checkMerge(*second, *first, *result, key, false);
        });
        tests.run(prefix + "duplicates within and across input lists", [&] {
            first->length = second->length = 3;
            first->data[0] = makePaper(1, 2000, 10, "Charlie");
            first->data[1] = makePaper(1, 2010, 20, "Bravo");
            first->data[2] = makePaper(2, 2005, 15, "Delta");
            second->data[0] = makePaper(1, 2030, 90, "Alpha");
            second->data[1] = makePaper(3, 2020, 60, "Foxtrot");
            second->data[2] = makePaper(3, 2025, 80, "Echo");
            checkMerge(*first, *second, *result, key, false);
            checkMerge(*first, *second, *result, key, true);
        });
        tests.run(prefix + "exact capacity and atomic overflow", [&] {
            first->length = MAX_PAPERS - 1;
            for (int index = 0; index < first->length; ++index) {
                first->data[index] = makePaper(index, 2020, 10, "Sample");
            }
            second->data[0] = makePaper(MAX_PAPERS - 1, 2020, 10, "Sample");
            second->data[1] = makePaper(MAX_PAPERS, 2020, 10, "Sample");
            second->length = 1;
            checkMerge(*first, *second, *result, key, false);
            second->length = 2;
            checkMerge(*first, *second, *result, key, false);
            checkMerge(*first, *second, *result, key, true);
            second->data[1].id = 0;
            checkMerge(*first, *second, *result, key, true);
        });
    }
    tests.run("benchmark sorting consistency across 18 datasets", runBenchmarks);
    return tests.finish();
}
