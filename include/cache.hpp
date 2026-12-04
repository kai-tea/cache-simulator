#ifndef CACHE_HPP
#define CACHE_HPP

#include <stack> 
#include <systemc>
#include "cacheStorage.hpp"

//#include "simulation.h"

using namespace sc_core;

SC_MODULE(CACHE){
public: 
    // Inputs
    sc_in<bool> clk;
    sc_in<uint32_t> addr;
    sc_in<uint32_t> wdata;
    sc_in<bool> r, w;

    sc_in<bool> mem_ready;
    sc_in<uint32_t> mem_rdata;

    // Outputs
    sc_out<uint32_t> rdata;
    sc_out<bool> ready;
    sc_out<bool> miss;

    sc_out<uint32_t> mem_addr, mem_wdata;
    sc_out<bool> mem_r, mem_w;

    // Struktur
    uint8_t cache_levels;
    uint32_t cacheline_size;

    CACHE(
        sc_module_name name,
        uint8_t mem_cache_levels, 
        uint32_t mem_cacheline_size,
        uint32_t num_lines_l1, uint32_t latency_cache_l1, 
        uint32_t num_lines_l2, uint32_t latency_cache_l2, 
        uint32_t num_lines_l3, uint32_t latency_cache_l3,
        uint8_t mapping_strategy
    ); 

    uint8_t getCacheLineContent(uint32_t level, uint32_t lineIndex, uint32_t index); 

    // Elapsed Time
    uint32_t show_time();

    void printMap();

private: 
    CACHE_STORAGE l1_cache, l2_cache, l3_cache; 

    uint32_t currentaddr, currentvalue, valueMissed, addr_requesting;
    std::stack<uint32_t> addr_toRead;

    // Flags
    bool reading, writing;
    bool mainMemReading, mainMemWriting; 
    bool cache1Writing, cache2Writing, cache3Writing;

    // Signals of l1_cache, l2_cache, l3_cache
    sc_signal<bool>     l1_r, l2_r, l3_r;
    sc_signal<bool>     l1_w, l2_w, l3_w;
    sc_signal<uint32_t> l1_addr, l2_addr, l3_addr;
    sc_signal<uint32_t> l1_wdata, l2_wdata, l3_wdata;

    sc_signal<bool>     l1_ready, l2_ready, l3_ready;
    sc_signal<bool>     l1_miss, l2_miss, l3_miss;
    sc_signal<uint32_t> l1_out, l2_out, l3_out;

    void behavior(); 

    // Helper functions
    void resetCacheInputAndOutputs();
    void startRead(uint32_t address);
    void startWrite(uint32_t address, uint32_t value);

    bool checkCacheReady();
    void checkMemReady();
    void readResultCheck();
    void writeResultCheck();

    void cache1readVal(uint32_t address);
    void cache2readVal(uint32_t address);
    void cache3readVal(uint32_t address);

    void cache1writeVal(uint32_t address, uint32_t value);
    void cache2writeVal(uint32_t address, uint32_t value);
    void cache3writeVal(uint32_t address, uint32_t value);

    void mainMemwriteVal(uint32_t address, uint32_t value);
    void memoryMiss(uint32_t address);
    void writeToCache(u_int32_t address, u_int32_t value); 
};

#endif // CACHE_HPP