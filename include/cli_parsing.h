#ifndef CLI_PARSING_H
#define CLI_PARSING_H

#include <stdint.h>

struct Config {
    const char* inputfile; 
    uint32_t cycles;
    const char* tracefile;
    uint8_t  numCacheLevels;
    uint32_t cachelineSize;
    uint32_t numLinesL1;
    uint32_t numLinesL2;
    uint32_t numLinesL3;
    uint32_t latencyCacheL1;
    uint32_t latencyCacheL2;
    uint32_t latencyCacheL3;
    uint8_t  mappingStrategy;
    uint32_t numRequests;
    struct Request* requests; 
}; 

int parse_cli(int argc, char* argv[], const char** input_file, struct Config* cfg);

#endif //CLI_PARSING_H