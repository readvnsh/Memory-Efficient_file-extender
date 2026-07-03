#include "diff_query.hpp"
#include "reporting.hpp"

DiffQuery::DiffQuery(std::string v1, std::string v2, std::string w) : v1(v1), v2(v2), word(w) {}

void DiffQuery::execute(const std::unordered_map<std::string, std::unordered_map<std::string, int>>& allVersions) {
    int c1 = (allVersions.count(v1) && allVersions.at(v1).count(word)) ? allVersions.at(v1).at(word) : 0;
    int c2 = (allVersions.count(v2) && allVersions.at(v2).count(word)) ? allVersions.at(v2).at(word) : 0;
    printQueryResult(v1, v2, word, c1 - c2);
}
