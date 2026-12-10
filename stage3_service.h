#pragma once

#include "paper.h"

#include <string>

bool loadPaperListTo(const std::string& filename, PaperList& target);
void displayPaperList(const PaperList& list);
