#pragma once
#include "paper.h"

enum class SortKey { YearDesc, CitationsDesc, TitleAsc };
bool paperComesBefore(const Paper& a, const Paper& b, SortKey key);
void sortPapers(PaperList& list, SortKey key);
