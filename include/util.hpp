#ifndef UTIL_HPP
#define UTIL_HPP

#include <string>
#include <cstdint>

// get hex of value with leading zeros
std::string getHexFill(uint32_t value);

// get hex of value without leading zeros
std::string getHex(uint32_t value);

#endif // UTIL_HPP