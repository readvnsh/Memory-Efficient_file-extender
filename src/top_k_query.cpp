#include "top_k_query.hpp"

#include <algorithm>
#include <iostream>
#include <vector>

TopKQuery::TopKQuery(std::string v, int k) : version(v), k(k) {}

void TopKQuery::execute(const std::unordered_map<std::string, std::unordered_map<std::string, int>>& allVersions) {
    if (allVersions.find(version) == allVersions.end()) return;

    auto& idx = allVersions.at(version);
    std::vector<std::pair<std::string, int>> sortedWords(idx.begin(), idx.end());

    std::sort(sortedWords.begin(), sortedWords.end(), [](const auto& a, const auto& b) {
        if (a.second != b.second) return a.second > b.second;
        return a.first < b.first;
    });

    std::cout << "Version: " << version << "\nTop " << k << " words:" << std::endl;
    for (int i = 0; i < k && i < static_cast<int>(sortedWords.size()); ++i) {
        std::cout << sortedWords[i].first << ": " << sortedWords[i].second << std::endl;
    }
}
