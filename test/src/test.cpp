#include "simulation.h"
#include "csv_parsing.h"

#include <cassert>
#include <cstdint>   
#include <iostream>
#include <string>


// similar to Config in cli_parsing.h 
// but without cycles, requests and tracefile
struct TestConfig {
    uint8_t  numCacheLevels;
    uint32_t cachelineSize;
    uint32_t numLinesL1;
    uint32_t numLinesL2;
    uint32_t numLinesL3;
    uint32_t latencyCacheL1;
    uint32_t latencyCacheL2;
    uint32_t latencyCacheL3;
    uint8_t  mappingStrategy;
};

// TestCase with name, requests and expected results 
struct TestCase {
    std::string name;
    TestConfig  cfg;
    uint32_t    cycles;
    Request*    requests;
    uint32_t    numRequests;
    uint32_t    expectedHits;
    uint32_t    expectedMisses;
};

// single csv test file descriptor
struct CsvTestFile {
    const char* filename;
    TestConfig  cfg;
    uint32_t    cycles;
    uint32_t    expectedHits;
    uint32_t    expectedMisses;
};

// runs the given TestCase 
static void run_test(const std::string& name,
                     const TestConfig& cfg,
                     uint32_t cycles,
                     Request* requests,
                     uint32_t numRequests,
                     uint32_t expectedHits,
                     uint32_t expectedMisses) {
    Result res = run_simulation(
        cycles,
        nullptr,
        cfg.numCacheLevels,
        cfg.cachelineSize,
        cfg.numLinesL1,
        cfg.numLinesL2,
        cfg.numLinesL3,
        cfg.latencyCacheL1,
        cfg.latencyCacheL2,
        cfg.latencyCacheL3,
        cfg.mappingStrategy,
        numRequests,
        requests
    );

    std::cout << "TEST ["<< name <<"]: hits="<< res.hits <<", misses="<< res.misses << std::endl;

    assert(res.hits   == expectedHits);
    assert(res.misses == expectedMisses);

    std::cout << "PASS: hits=" << res.hits 
              << ", misses=" << res.misses << "\n";
}


static const TestConfig cfg_direct_mapped = {
    1,  // levels
    4,  // cachelineSize
    16,  // L1 lines
    0,   // L2
    0,   // L3
    1,   // latency L1
    0,   // latency L2
    0,   // latency L3
    0    // direct-mapped
};

static const TestConfig cfg_fully_associative = {
    1,  // levels
    4,  // cachelineSize
    16,  // L1 lines
    0,   // L2
    0,   // L3
    1,   // latency L1
    0,   // latency L2
    0,   // latency L3
    1    // fully-associative
};

static const TestConfig cfg_fully_associative_3level = {
    3,  // levels
    8,  // cachelineSize
    16,  // L1 lines
    0,   // L2
    0,   // L3
    1,   // latency L1
    0,   // latency L2
    0,   // latency L3
    1    // fully-associative
};

// parses csv file and runs its tests
static bool parse_and_run(const CsvTestFile& tf) {
    Request* requests = nullptr;
    int numReq = parse_csv(tf.filename, &requests);
    if (numReq < 0) {
        std::cerr << "Error: failed to parse CSV '" << tf.filename << "'\n";
        return false;
    }

    run_test(tf.filename,
             tf.cfg,
             tf.cycles,
             requests,
             static_cast<uint32_t>(numReq),
             tf.expectedHits,
             tf.expectedMisses);

    std::free(requests);
    return true;
}

int main() {
    // List of csv tests
    static const CsvTestFile testFiles[] = {
        // struct CsvTestFile 
        // { const char* filename; TestConfig cfg; uint32_t cycles; uint32_t expectedHits; uint32_t expectedMisses; };
        {"test/lru/lru_test.csv", cfg_direct_mapped, 1000, 0, 4},
    };

    const uint32_t test_count = sizeof(testFiles)/sizeof(testFiles[0]); 
    uint32_t passed = 0;

    for (uint32_t i = 0; i < test_count; ++i) {
        if (parse_and_run(testFiles[i])) {
            ++passed;
        }
    }

    std::cout << "\n" << passed << "/" << test_count << " csv tests passed." << std::endl;

    return passed == test_count ? 0 : 1; 
}