#ifndef QUERY_HPP
#define QUERY_HPP

#include <string>
#include <unordered_map>

// Abstract base class for all query types. Each concrete subclass
// implements execute() to demonstrate runtime polymorphism: the caller
// holds a Query* and dynamic dispatch resolves the correct override.
class Query {
public:
    virtual void execute(const std::unordered_map<std::string, std::unordered_map<std::string, int>>& allVersions) = 0;
    virtual ~Query() {}
};

#endif // QUERY_HPP
