#ifndef STRING_UTILS_HPP
#define STRING_UTILS_HPP

#include <string>

// Lowercases a string; used to normalize the --word argument so that
// lookups in the (lowercase) index are case-insensitive.
std::string toLowerCopy(const std::string& s);

#endif // STRING_UTILS_HPP
