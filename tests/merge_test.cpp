#include "merge.h"
#include "loader.h"
#include <algorithm>
#include <climits>
#include <cstring>
#include <iostream>
#include <memory>
#include <random>
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <vector>

namespace {
int passed = 0, failed = 0;
void require(bool ok) { if (!ok) throw std::runtime_error("assertion failed"); }
template<class F> void test(const std::string& name, F run) {
    try { run(); ++passed; std::cout << "PASS " << name << '\n'; }
    catch (const std::exception& e) { ++failed; std::cout << "FAIL " << name << ": " << e.what() << '\n'; }
}
Paper paper(int id, int year, int citations, const char* title) {
    Paper p; p.id = id; p.year = year; p.citations = citations;
    std::strcpy(p.title, title); std::strcpy(p.authors, "Author");
    std::strcpy(p.keywords[0], "keyword"); p.keywordCount = 1;
    std::strcpy(p.abstractSnippet, "abstract"); return p;
}
bool equalPaper(const Paper& a, const Paper& b) {
    if (a.id != b.id || a.year != b.year || a.citations != b.citations ||
        a.keywordCount != b.keywordCount || std::strcmp(a.title, b.title) ||
        std::strcmp(a.authors, b.authors) || std::strcmp(a.abstractSnippet, b.abstractSnippet)) return false;
    for (int k = 0; k < MAX_KEYWORDS; ++k)
        if (std::strcmp(a.keywords[k], b.keywords[k])) return false;
    return true;
}
void order(PaperList& list, SortKey key) {
    std::stable_sort(list.data, list.data + list.length,
        [key](const Paper& a, const Paper& b) { return paperComesBefore(a, b, key); });
}
// Independent oracle: select preferred records in input-list order, then sort
// the concatenated selection. No two-pointer merge or production comparator.
std::vector<Paper> expected(const PaperList& a, const PaperList& b, SortKey key, bool dedup) {
    std::vector<Paper> out;
    std::unordered_set<int> ids;
    for (const PaperList* list : {&a, &b})
        for (int i = 0; i < list->length; ++i)
            if (!dedup || ids.insert(list->data[i].id).second) out.push_back(list->data[i]);
    std::stable_sort(out.begin(), out.end(), [key](const Paper& x, const Paper& y) {
        switch (key) {
        case SortKey::YearDesc: if (x.year != y.year) return x.year > y.year; break;
        case SortKey::CitationsDesc: if (x.citations != y.citations) return x.citations > y.citations; break;
        case SortKey::TitleAsc: {
            const int c = std::strcmp(x.title, y.title); if (c) return c < 0; break;
        }
        }
        return x.id < y.id;
    });
    return out;
}
void verify(const PaperList& a, const PaperList& b, PaperList& out, SortKey key, bool dedup) {
    // Raw snapshots test the stronger requirement: no input bytes change.
    std::vector<unsigned char> beforeA(sizeof a), beforeB(sizeof b);
    std::memcpy(beforeA.data(), &a, sizeof a); std::memcpy(beforeB.data(), &b, sizeof b);
    const auto oracle = expected(a, b, key, dedup);
    out.length = 1; out.data[0] = paper(-99, 1, 2, "sentinel");
    std::vector<unsigned char> beforeOut(sizeof out);
    std::memcpy(beforeOut.data(), &out, sizeof out);
    const bool ok = mergeSortedPaperLists(a, b, out, key, dedup);
    require(std::memcmp(beforeA.data(), &a, sizeof a) == 0);
    require(std::memcmp(beforeB.data(), &b, sizeof b) == 0);
    require(ok == (oracle.size() <= MAX_PAPERS));
    if (!ok) { require(std::memcmp(beforeOut.data(), &out, sizeof out) == 0); return; }
    require(out.length == static_cast<int>(oracle.size()));
    for (int i = 0; i < out.length; ++i) require(equalPaper(out.data[i], oracle[i]));
}
} // namespace

int main(int argc, char** argv) {
    auto a = std::make_unique<PaperList>();
    auto b = std::make_unique<PaperList>();
    auto out = std::make_unique<PaperList>();
    for (SortKey key : {SortKey::YearDesc, SortKey::CitationsDesc, SortKey::TitleAsc}) {
        const std::string suffix = " key=" + std::to_string(static_cast<int>(key));
        test("empty + empty" + suffix, [&] { a->length = b->length = 0; verify(*a,*b,*out,key,false); });
        test("empty + singleton, both directions" + suffix, [&] {
            a->length=0; b->length=1; b->data[0]=paper(1,2020,30,"Alpha");
            verify(*a,*b,*out,key,false); verify(*b,*a,*out,key,true);
        });
        test("interleaved, equal keys and boundary IDs" + suffix, [&] {
            a->length=b->length=3;
            a->data[0]=paper(INT_MIN,2020,40,"Alpha"); a->data[1]=paper(2,2022,10,"Gamma");
            a->data[2]=paper(4,2020,40,"Alpha"); b->data[0]=paper(INT_MAX,2020,40,"Alpha");
            b->data[1]=paper(3,2021,20,"Beta"); b->data[2]=paper(0,2020,40,"");
            order(*a,key); order(*b,key); verify(*a,*b,*out,key,false); verify(*a,*b,*out,key,true);
        });
        test("conflicts prefer first, duplicates within both lists" + suffix, [&] {
            a->length=b->length=4;
            a->data[0]=paper(7,2000,1,"Zulu"); a->data[1]=paper(7,1990,0,"Zulu2");
            a->data[2]=paper(8,2010,3,"Middle"); a->data[3]=a->data[2];
            b->data[0]=paper(7,2030,999,"Aardvark"); b->data[1]=paper(9,2022,8,"Bravo");
            b->data[2]=paper(9,2000,1,"Later"); b->data[3]=paper(8,2025,99,"Ahead");
            order(*a,key); order(*b,key); verify(*a,*b,*out,key,false); verify(*a,*b,*out,key,true);
        });
        test("exact capacity and overflow, with and without dedup" + suffix, [&] {
            a->length=MAX_PAPERS; b->length=0;
            for(int i=0;i<MAX_PAPERS;++i) a->data[i]=paper(i,2020,10,"Same");
            verify(*a,*b,*out,key,false); b->length=1; b->data[0]=a->data[0];
            verify(*a,*b,*out,key,false); verify(*a,*b,*out,key,true);
            b->data[0].id=MAX_PAPERS; verify(*a,*b,*out,key,true);
            b->length=MAX_PAPERS;
            for(int i=0;i<MAX_PAPERS;++i) b->data[i]=a->data[i];
            verify(*a,*b,*out,key,true);
        });
        test("same input twice" + suffix, [&] {
            a->length=1; a->data[0]=paper(1,2020,2,"A");
            verify(*a,*a,*out,key,false); verify(*a,*a,*out,key,true);
        });
        test("unsorted input rejected atomically" + suffix, [&] {
            a->length=2; b->length=0; a->data[0]=paper(2,2020,2,"A"); a->data[1]=paper(1,2020,2,"A");
            out->length=1; out->data[0]=paper(77,2020,1,"unchanged");
            require(!mergeSortedPaperLists(*a,*b,*out,key)); require(out->length==1 && out->data[0].id==77);
            require(!mergeSortedPaperLists(*b,*a,*out,key,true));
        });
        test("fixed-seed randomized oracle, 80 cases" + suffix, [&] {
            std::mt19937 rng(20261201);
            for(int run=0;run<80;++run) {
                a->length=static_cast<int>(rng()%70); b->length=static_cast<int>(rng()%70);
                for(PaperList* list : {a.get(),b.get()}) for(int i=0;i<list->length;++i) {
                    const auto title=std::string("Title ")+std::to_string(rng()%10);
                    list->data[i]=paper(static_cast<int>(rng()%40)-10,2000+static_cast<int>(rng()%5),
                                        static_cast<int>(rng()%20),title.c_str());
                }
                order(*a,key); order(*b,key); verify(*a,*b,*out,key,false); verify(*a,*b,*out,key,true);
            }
        });
    }
    test("invalid lengths, key, title and output alias", [&] {
        a->length=0; b->length=0; out->length=17;
        require(!mergeSortedPaperLists(*a,*b,*out,static_cast<SortKey>(99)));
        for(int invalid : {-1,MAX_PAPERS+1}) {
            a->length=invalid; require(!mergeSortedPaperLists(*a,*b,*out,SortKey::YearDesc));
            require(!mergeSortedPaperLists(*b,*a,*out,SortKey::YearDesc));
        }
        a->length=1; a->data[0]=paper(1,2020,1,"A");
        require(!mergeSortedPaperLists(*a,*b,*a,SortKey::YearDesc));
        require(!mergeSortedPaperLists(*a,*b,*b,SortKey::YearDesc));
        std::memset(a->data[0].title,'x',sizeof a->data[0].title);
        require(!mergeSortedPaperLists(*a,*b,*out,SortKey::TitleAsc)); require(out->length==17);
    });
    test("50 real papers, all keys, both merge modes", [&] {
        require(loadPapers(argc > 1 ? argv[1] : "papers.txt")); require(g_papers.length==50);
        for(SortKey key : {SortKey::YearDesc,SortKey::CitationsDesc,SortKey::TitleAsc}) {
            a->length=b->length=0;
            for(int i=0;i<g_papers.length;++i) {
                PaperList& target=(i%2==0)?*a:*b;
                target.data[target.length++]=g_papers.data[i];
            }
            order(*a,key); order(*b,key); verify(*a,*b,*out,key,false); verify(*a,*b,*out,key,true);
        }
    });
    std::cout << "RESULT: " << passed << " passed, " << failed << " failed\n";
    return failed ? 1 : 0;
}
