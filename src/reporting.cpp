#include "reporting.hpp"

void printQueryResult(const std::string& version, const std::string& word, int count) {
    std::cout << "Version: " << version << "\nWord '" << word << "' frequency: " << count << std::endl;
}

void printQueryResult(const std::string& v1, const std::string& v2, const std::string& word, int diff) {
    std::cout << "Versions: " << v1 << " vs " << v2 << "\nDifference for '" << word << "': " << diff << std::endl;
}
