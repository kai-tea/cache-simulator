#include "util.hpp"
#include <sstream>
#include <iomanip>

std::string getHexFill(uint32_t value) {
    std::stringstream ss;
    ss << "0x" << std::hex << std::nouppercase 
       << std::setw(8) << std::setfill('0') 
       << value << std::dec;
    return ss.str();
}

std::string getHex(uint32_t value) {
    std::stringstream ss;
    ss << "0x" << std::hex << std::nouppercase 
       << value << std::dec;
    return ss.str();
}