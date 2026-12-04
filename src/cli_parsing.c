#include "cli_parsing.h"
#include "debug_flag.h"

#include <getopt.h>
#include <stdio.h>
#include <string.h>

#include <stdlib.h>
#include <errno.h>

// set definition for global debug flag
uint8_t debugEnabled = 0; 

const uint32_t DEFAULT_CYCLES = 10000; 
const uint8_t DEFAULT_NUM_CACHE_LEVELS = 3; 
const uint32_t DEFAULT_CACHELINE_SIZE = 8; 
const uint32_t DEFAULT_NUM_LINES_L1 = 32; 
const uint32_t DEFAULT_NUM_LINES_L2 = 64; 
const uint32_t DEFAULT_NUM_LINES_L3 = 128; 
const uint32_t DEFAULT_LATENCY_L1 = 4; 
const uint32_t DEFAULT_LATENCY_L2 = 10; 
const uint32_t DEFAULT_LATENCY_L3 = 30; 
const uint8_t DEFAULT_MAPPING_STRATEGY = 1; 

const char* usage_msg = 
    "Usage: %s [options] <file>     Run Simulation\n"
    "   or: %s -d [options] <file>  Enable debugging\n"
    "   or: %s -h                   Show help message and exit\n";

void print_usage(const char* programm_name){
    printf(usage_msg, programm_name, programm_name, programm_name);
}

void print_help(const char* programm_name){
    print_usage(programm_name); 
    printf("\n"); 
    printf("   --cycles <uint32_t>             number of cycles to simulate (default = %u)\n", DEFAULT_CYCLES); 
    printf("   --num-cache-levels <uint8_t>    number of cache-levels (min. 1, max. 3, default = %u)\n", DEFAULT_NUM_CACHE_LEVELS); 
    printf("   --cacheline-size <uint32_t>     size of a cacheline in bytes (min. 4, default = %u)\n", DEFAULT_CACHELINE_SIZE); 
    printf("   --num-lines-l1 <uint32_t>       number of cachelines in L1-cache (default = %u)\n", DEFAULT_NUM_LINES_L1); 
    printf("   --num-lines-l2 <uint32_t>       number of cachelines in L2-cache (default = %u)\n", DEFAULT_NUM_LINES_L2); 
    printf("   --num-lines-l3 <uint32_t>       number of cachelines in L3-cache (default = %u)\n", DEFAULT_NUM_LINES_L3); 
    printf("   --latency-cache-l1 <uint32_t>   latency of L1-cache in clockcycles (default = %u)\n", DEFAULT_LATENCY_L1); 
    printf("   --latency-cache-l2 <uint32_t>   latency of L2-cache in clockcycles (default = %u)\n", DEFAULT_LATENCY_L2); 
    printf("   --latency-cache-l3 <uint32_t>   latency of L3-cache in clockcycles (default = %u)\n", DEFAULT_LATENCY_L3);
    printf("   --mapping-strategy <uint8_t>    mapping-strategy (0 = direct mapped, 1 = fully associative, default = %u)\n", DEFAULT_MAPPING_STRATEGY); 
    printf("   --debug     Enable debugging\n"); 
    printf("   --help      Show help message (this text) and exit\n");
}

enum OPTION {
    OPTION_CYCLES,
    OPTION_NUM_CACHE_LEVELS,
    OPTION_CACHELINE_SIZE, 
    OPTION_NUM_LINES_L1, 
    OPTION_NUM_LINES_L2, 
    OPTION_NUM_LINES_L3, 
    OPTION_LATENCY_L1, 
    OPTION_LATENCY_L2, 
    OPTION_LATENCY_L3, 
    OPTION_MAPPING_STRATEGY, 
    OPTION_TRACE_FILE
}; 

void set_default_Options(struct Config* cfg){
    cfg->cycles = DEFAULT_CYCLES; 
    cfg->numCacheLevels = DEFAULT_NUM_CACHE_LEVELS; 
    cfg->cachelineSize = DEFAULT_CACHELINE_SIZE; 
    cfg->numLinesL1 = DEFAULT_NUM_LINES_L1; 
    cfg->numLinesL2 = DEFAULT_NUM_LINES_L2; 
    cfg->numLinesL3 = DEFAULT_NUM_LINES_L3; 
    cfg->latencyCacheL1 = DEFAULT_LATENCY_L1; 
    cfg->latencyCacheL2 = DEFAULT_LATENCY_L2; 
    cfg->latencyCacheL3 = DEFAULT_LATENCY_L3; 
    cfg->mappingStrategy = DEFAULT_MAPPING_STRATEGY; 
    cfg->tracefile = NULL;
}

static struct option long_options[] = {
    {"cycles",              required_argument, 0, OPTION_CYCLES}, 
    {"num-cache-levels",    required_argument, 0, OPTION_NUM_CACHE_LEVELS}, 
    {"cacheline-size",      required_argument, 0, OPTION_CACHELINE_SIZE}, 
    {"num-lines-l1",        required_argument, 0, OPTION_NUM_LINES_L1}, 
    {"num-lines-l2",        required_argument, 0, OPTION_NUM_LINES_L2}, 
    {"num-lines-l3",        required_argument, 0, OPTION_NUM_LINES_L3}, 
    {"latency-cache-l1",    required_argument, 0, OPTION_LATENCY_L1}, 
    {"latency-cache-l2",    required_argument, 0, OPTION_LATENCY_L2}, 
    {"latency-cache-l3",    required_argument, 0, OPTION_LATENCY_L3}, 
    {"mapping-strategy",    required_argument, 0, OPTION_MAPPING_STRATEGY}, 
    {"tf",                  optional_argument, 0, OPTION_TRACE_FILE},
    {"debug",               no_argument,       0, 'd'}, 
    {"help",                no_argument,       0, 'h'}, 
    {0, 0, 0, 0}
}; 

int arg_to_uint32(char* c, uint32_t* u, char* option){
    errno = 0; 
    char* endptr; 

    unsigned long val = strtoul(c, &endptr, 10); 

    if (endptr == c || *endptr != '\0') {
        fprintf(stderr, "%s could not be converted to unsigned\n", option);
        return 1;
    } 
    else if (errno == ERANGE || val > UINT32_MAX){
        fprintf(stderr, "number doesn't fit into uint32_t\n");
        return 1;
    }

    *u = (uint32_t) val; 

    return 0;
}

int arg_to_uint8(char* c, uint8_t* u, char* option){
    errno = 0;
    char* endptr;

    unsigned long val = strtoul(c, &endptr, 10);

    if (endptr == c || *endptr != '\0') {
        fprintf(stderr, "%s could not be converted to unsigned", option);
        return 1;
    }
    else if (errno == ERANGE || val > UINT8_MAX) {
        fprintf(stderr, "number doesn't fit into uint8_t");
        return 1;
    }

    *u = (uint8_t) val; 

    return 0;
}

int is_power_of_two(uint32_t u){
    return (u & (u - 1)) == 0;
}

// correct order: num-lines-l1 < num-lines-l2 < num-lines-l3
// returns 1 if the num-lines arguments in the config are in the correct order
// returns 0 otherwise
/**
 * 
 *
 * @n: The number to check.
 *
 * @return: 1 if the set num-lines in the config are in the correct order (num-lines-l1 < num-lines-l2 < num-lines-l3) and 0 otherwise
 */
int validate_num_lines(struct Config* cfg){
    int res = 1; 

    // Check right order L1 < L2 < L3
    if (cfg->numCacheLevels >= 2){
        if (!(cfg->numLinesL1 < cfg->numLinesL2)){
            fprintf(stderr, "Error: L1 cache size (%u) should be less than L2 cache size (%u)\n", cfg->latencyCacheL1, cfg->latencyCacheL2);
            res = 0; 
        }
    }
    if (cfg -> numCacheLevels == 3){
        if (!(cfg->numLinesL2 < cfg->numLinesL3)){
            fprintf(stderr, "Error: L2 cache size (%u) should be less than L3 cache size (%u)\n", cfg->latencyCacheL1, cfg->latencyCacheL2);
            res = 0; 
        }
    }
    
    return res; 
}

int validate_latencies(struct Config* cfg){
    int res = 1; 

    // Check that no cache latency larger than main memory latency
    if (cfg->latencyCacheL1 > 100) {
        fprintf(stderr, "Error: L1 cache latency (%u) should not exceed 100 cycles (main memory latency)\n", cfg->latencyCacheL1);
        res = 0;
    }
    if (cfg->numCacheLevels >= 2 && cfg->latencyCacheL2 > 100) {
        fprintf(stderr, "Error: L2 cache latency (%u) should not exceed 100 cycles (main memory latency)\n", cfg->latencyCacheL2);
        res = 0;
    }
    if (cfg->numCacheLevels == 3 && cfg->latencyCacheL3 > 100) {
        fprintf(stderr, "Error: L3 cache latency (%u) should not exceed 100 cycles (main memory latency)\n", cfg->latencyCacheL3);
        res = 0;
    }

    // Check right order L1 < L2 < L3
    if (cfg->numCacheLevels >= 2){
        if (!(cfg->latencyCacheL1 < cfg->latencyCacheL2)){
            fprintf(stderr, "Error: L1 cache latency (%u) should be less than L2 cache latency (%u)\n", cfg->latencyCacheL1, cfg->latencyCacheL2);
            res = 0; 
        }
    }
    if (cfg->numCacheLevels == 3){
        if (!(cfg->latencyCacheL2 < cfg->latencyCacheL3)){
            fprintf(stderr, "Error: L2 cache latency (%u) should be less than L3 cache latency (%u)\n", cfg->latencyCacheL2, cfg->latencyCacheL3);
            res = 0; 
        }
    }
    
    return res; 
}


int parse_cli(int argc, char* argv[], const char** input_file, struct Config* cfg){
    set_default_Options(cfg);

    const char* programm_name = argv[0];

    int opt;
    while ((opt = getopt_long(argc, argv, "hd", long_options, NULL)) != -1){
        switch (opt) {
            case OPTION_CYCLES:
                if (arg_to_uint32(optarg, &cfg->cycles, "cycles") != 0){
                    return EXIT_FAILURE;
                }
                if (cfg->cycles == 0){
                    fprintf(stderr, "cycles should not be 0\n"); 
                    return EXIT_FAILURE; 
                }
                break;
            case OPTION_NUM_CACHE_LEVELS:
                if (arg_to_uint8(optarg, &cfg->numCacheLevels, "num-cache-levels") != 0){
                    return EXIT_FAILURE;
                }
                if (cfg->numCacheLevels == 0 || cfg->numCacheLevels > 3){
                    fprintf(stderr, "num-cache-levels should be between 1 and 3\n"); 
                    return EXIT_FAILURE; 
                }
                break;
            case OPTION_CACHELINE_SIZE:
                if (arg_to_uint32(optarg, &cfg->cachelineSize, "cache-line-size") != 0){
                    return EXIT_FAILURE;
                }
                if (cfg->cachelineSize < 4){
                    fprintf(stderr, "cache-lines-size should not be lower than 4\n"); 
                    return EXIT_FAILURE; 
                }
                if (!is_power_of_two(cfg->cachelineSize)){
                    fprintf(stderr, "cache-lines-size should be a power a 2\n"); 
                    return EXIT_FAILURE;
                }
                break;
            case OPTION_NUM_LINES_L1:
                if (arg_to_uint32(optarg, &cfg->numLinesL1, "num-lines-l1") != 0){
                    return EXIT_FAILURE;
                }
                break;
            case OPTION_NUM_LINES_L2:
                if (arg_to_uint32(optarg, &cfg->numLinesL2, "num-lines-l2") != 0){
                    return EXIT_FAILURE;
                }
                break;
            case OPTION_NUM_LINES_L3:
                if (arg_to_uint32(optarg, &cfg->numLinesL3, "num-lines-l3") != 0){
                    return EXIT_FAILURE;
                }
                break;
            case OPTION_LATENCY_L1:
                if (arg_to_uint32(optarg, &cfg->latencyCacheL1, "latency-cache-l1") != 0){
                    return EXIT_FAILURE;
                }
                break;
            case OPTION_LATENCY_L2:
                if (arg_to_uint32(optarg, &cfg->latencyCacheL2, "latency-cache-l2") != 0){
                    return EXIT_FAILURE;
                }
                break;
            case OPTION_LATENCY_L3:
                if (arg_to_uint32(optarg, &cfg->latencyCacheL3, "latency-cache-l3") != 0){
                    return EXIT_FAILURE;
                }
                break;
            case OPTION_MAPPING_STRATEGY:
                if (arg_to_uint8(optarg, &cfg->mappingStrategy, "mapping-strategy") != 0) {
                    return EXIT_FAILURE;
                }
                if (cfg->mappingStrategy != 0 && cfg->mappingStrategy != 1) {
                    fprintf(stderr, "mapping-strategy should be 0 (direct mapped) or 1 (fully associative)\n");
                    return EXIT_FAILURE;
                }
                break;
            case OPTION_TRACE_FILE: 
                // sets the name of the trace file to "trace" if none is provided
                cfg->tracefile = optarg ? optarg : "trace";
                break; 
            case 'd':    
                debugEnabled = 1;
                break;
            case 'h':
                print_help(programm_name); 
                exit(EXIT_SUCCESS); 
            case '?': 
                // Unknown option
                fprintf(stderr, "Unknown option: -%c\n", optopt); 
                return EXIT_FAILURE; 
            default:
                // This should not happen
                fprintf(stderr, "Unexpected error while parsing options.\n"); 
                return EXIT_FAILURE; 
        }
    }

    if (!validate_num_lines(cfg)){
        return EXIT_FAILURE; 
    }
    if (!validate_latencies(cfg)){
        return EXIT_FAILURE; 
    }

    if (optind >= argc){
        fprintf(stderr, "Error: No input file specified.\n"); 
        print_usage(programm_name); 
        return EXIT_FAILURE; 
    }

    *input_file = argv[optind++]; 
    if (optind < argc) {
        fprintf(stderr, "Error: Too many input files specified.\n");
        print_usage(programm_name); 
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS; 
}