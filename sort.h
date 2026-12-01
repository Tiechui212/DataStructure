#pragma once
#include "paper.h"

// Shared stage-three contract. A supplies these implementations in sort.cpp.
enum class SortKey { YearDesc, CitationsDesc, TitleAsc };
bool paperComesBefore(const Paper& a, const Paper& b, SortKey key);
void sortPapers(PaperList& list, SortKey key);
