#include "word_count_query.hpp"
#include "reporting.hpp"

#include <iostream>

WordCountQuery::WordCountQuery(std::string v, std::string w) : version(v), word(w) {}

void WordCountQuery::execute(const std::unordered_map<std::string, std::unordered_map<std::string, int>>& allVersions) {
    if (allVersions.find(version) == allVersions.end()) {
        std::cout << "Error: Version " << version << " not found." << std::endl;
        return;
    }
    auto& idx = allVersions.at(version);
    int count = (idx.count(word)) ? idx.at(word) : 0;
    printQueryResult(version, word, count);
}
