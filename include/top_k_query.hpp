#ifndef TOP_K_QUERY_HPP
#define TOP_K_QUERY_HPP

#include "query.hpp"

// Reports the K most frequent words in a single version's index, sorted
// by descending frequency (ties broken alphabetically).
class TopKQuery : public Query {
    std::string version;
    int k;

public:
    TopKQuery(std::string v, int k);
    void execute(const std::unordered_map<std::string, std::unordered_map<std::string, int>>& allVersions) override;
};

#endif // TOP_K_QUERY_HPP
