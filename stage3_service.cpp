#include "stage3_service.h"

#include <cstring>
#include <fstream>
#include <iostream>
#include <memory>
#include <sstream>
#include <vector>

namespace {

std::vector<std::string> splitFields(const std::string& line) {
    std::vector<std::string> fields;
    std::size_t start = 0;
    while (true) {
        const std::size_t position = line.find('|', start);
        if (position == std::string::npos) {
            fields.push_back(line.substr(start));
            return fields;
        }
        fields.push_back(line.substr(start, position - start));
        start = position + 1;
    }
}

template <std::size_t N>
bool copyField(char (&destination)[N], const std::string& source) {
    if (source.size() >= N) {
        return false;
    }
    std::memcpy(destination, source.c_str(), source.size() + 1);
    return true;
}

bool parseInteger(const std::string& text, int& value) {
    std::istringstream input(text);
    return !text.empty() && (input >> value) && (input >> std::ws).eof();
}

bool parsePaper(const std::string& line, Paper& paper) {
    const std::vector<std::string> fields = splitFields(line);
    if (fields.size() != 12) {
        return false;
    }

    Paper parsed;
    if (!parseInteger(fields[0], parsed.id) ||
        !copyField(parsed.title, fields[1]) ||
        !copyField(parsed.authors, fields[2])) {
        return false;
    }

    for (int i = 0; i < MAX_KEYWORDS; ++i) {
        if (!copyField(parsed.keywords[i], fields[3 + i])) {
            return false;
        }
        if (!fields[3 + i].empty()) {
            ++parsed.keywordCount;
        }
    }

    if (!parseInteger(fields[9], parsed.year) ||
        !parseInteger(fields[10], parsed.citations) ||
        !copyField(parsed.abstractSnippet, fields[11])) {
        return false;
    }
    paper = parsed;
    return true;
}

}

bool loadPaperListTo(const std::string& filename, PaperList& target) {
    std::ifstream input(filename.c_str());
    if (!input.is_open()) {
        return false;
    }

    std::string header;
    if (!std::getline(input, header)) {
        return false;
    }

    std::unique_ptr<PaperList> loaded(new PaperList);
    std::string line;
    while (std::getline(input, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (line.empty()) {
            continue;
        }
        if (loaded->length >= MAX_PAPERS ||
            !parsePaper(line, loaded->data[loaded->length])) {
            return false;
        }
        ++loaded->length;
    }

    if (input.bad()) {
        return false;
    }
    target = *loaded;
    return true;
}

void displayPaperList(const PaperList& list) {
    if (list.length < 0 || list.length > MAX_PAPERS) {
        std::cerr << "显示失败：论文列表长度无效。\n";
        return;
    }
    if (list.length == 0) {
        std::cout << "暂无论文数据。\n";
        return;
    }

    std::cout << "共有 " << list.length << " 篇论文：\n";
    for (int i = 0; i < list.length; ++i) {
        const Paper& paper = list.data[i];
        if (std::memchr(paper.title, '\0', sizeof paper.title) == nullptr) {
            std::cerr << "显示失败：论文标题格式无效。\n";
            return;
        }
        std::cout << "ID: " << paper.id << '\n'
                  << "标题: " << paper.title << '\n'
                  << "年份: " << paper.year << '\n'
                  << "引用次数: " << paper.citations << "\n\n";
    }
}
