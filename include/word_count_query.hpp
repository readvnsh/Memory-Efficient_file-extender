#ifndef WORD_COUNT_QUERY_HPP
#define WORD_COUNT_QUERY_HPP

#include "query.hpp"

// Reports how many times a single word appears in a single version's index.
class WordCountQuery : public Query {
    std::string version, word;

public:
    WordCountQuery(std::string v, std::string w);
    void execute(const std::unordered_map<std::string, std::unordered_map<std::string, int>>& allVersions) override;
};

#endif // WORD_COUNT_QUERY_HPP
