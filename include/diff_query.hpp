#ifndef DIFF_QUERY_HPP
#define DIFF_QUERY_HPP

#include "query.hpp"

// Reports the difference in frequency of a word between two versions
// (count in v1 minus count in v2).
class DiffQuery : public Query {
    std::string v1, v2, word;

public:
    DiffQuery(std::string v1, std::string v2, std::string w);
    void execute(const std::unordered_map<std::string, std::unordered_map<std::string, int>>& allVersions) override;
};

#endif // DIFF_QUERY_HPP
