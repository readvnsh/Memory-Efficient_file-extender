#ifndef REPORTING_HPP
#define REPORTING_HPP

#include <iostream>
#include <string>

// Generic template used to print a labeled metric (e.g. buffer size,
// elapsed time) regardless of its underlying type.
template <typename T>
void displayMetric(std::string label, T value, std::string unit = "") {
    std::cout << label << ": " << value << " " << unit << std::endl;
}

// Overloaded functions (same name, different parameter lists) used to
// print results for the single-version word query and the two-version
// difference query.
void printQueryResult(const std::string& version, const std::string& word, int count);
void printQueryResult(const std::string& v1, const std::string& v2, const std::string& word, int diff);

#endif // REPORTING_HPP
