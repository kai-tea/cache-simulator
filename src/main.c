#include "cli_parsing.h"
#include "csv_parsing.h"
#include "simulation.h"

#include <stdio.h>
#include <stdlib.h>
#include <errno.h>


extern struct Result run_simulation (
    uint32_t cycles,
    const char* tracefile,
    uint8_t numCacheLevels,
    uint32_t cachelineSize ,
    uint32_t numLinesL1 ,
    uint32_t numLinesL2,
    uint32_t numLinesL3,
    uint32_t latencyCacheL1,
    uint32_t latencyCacheL2,
    uint32_t latencyCacheL3,
    uint8_t mappingStrategy,
    uint32_t numRequests,
    struct Request* requests
);

int main(int argc, char* argv[]){
    const char* input_file = NULL;

    struct Config cfg = {0};
    if (parse_cli(argc, argv, &input_file, &cfg)){
        fprintf(stderr, "Error: failed to parse cli arguments\n"); 
        return EXIT_FAILURE; 
    }

    int numRequests = parse_csv(input_file, &cfg.requests); 
    if (numRequests < 0){
        fprintf(stderr, "Error: failed to parse csv file\n"); 
        return EXIT_FAILURE; 
    }
    cfg.numRequests = (uint32_t) numRequests; 

    struct Result res = run_simulation(
        cfg.cycles, 
        cfg.tracefile, 
        cfg.numCacheLevels, 
        cfg.cachelineSize, 
        cfg.numLinesL1, 
        cfg.numLinesL2, 
        cfg.numLinesL3, 
        cfg.latencyCacheL1, 
        cfg.latencyCacheL2,
        cfg.latencyCacheL3,
        cfg.mappingStrategy, 
        cfg.numRequests, 
        cfg.requests
    );

    free(cfg.requests); 

    printf("Cache Simulation Results:\n"); 
    printf("Cycles:     %u\n", res.cycles); 
    printf("Hits:       %u\n", res.hits); 
    printf("Misses:     %u\n", res.misses); 

    return EXIT_SUCCESS;
}