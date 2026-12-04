#ifndef CACHE_STORAGE_HPP
#define CACHE_STORAGE_HPP

#include <systemc>
#include <vector>
#include <map>
#include <cstring>

using namespace sc_core;

SC_MODULE(CACHE_STORAGE) {
public: 
    sc_in<bool> clk; 

    sc_in<bool> r;
    sc_in<bool> w;
    sc_in<uint32_t> addr;
    sc_in<uint32_t> wdata;

    sc_out<bool> ready;
    sc_out<bool> miss;
    sc_out<uint32_t> out;

    size_t cacheline_size;
    size_t num_lines;
    size_t latency;  

    uint8_t mapping_strategy; // 0 direct map, 1 fully assocoative
    uint32_t timeCounter;

    //Cache Struktur
    struct CacheLine{
        std::vector<uint8_t> data;
        uint32_t lastUsed;
    };

    std::map<uint32_t, CacheLine> Cache_Entries;


    CACHE_STORAGE(
        sc_module_name name, 
        uint32_t cacheline_size,
        uint32_t num_lines,
        uint32_t latency, 
        uint8_t mapping_strategy
    ); 

    // Get Byte for getCacheLineContent method
    uint8_t getByte(uint32_t lineIndex, uint32_t index); 
    void printMap();

private:
    void behavior(); 
    // Start the correct Operation when signal is read
    void startOperation(); 
    void readData(uint32_t addr); 
    void writeData(uint32_t address, uint32_t val); 
    uint32_t get(uint32_t address, bool& missed); 
    void set(uint32_t address, uint32_t val); 
    void newCachelineLRU(uint32_t tag);


    // Helper decode Address
    void decodeAddress(uint32_t address, uint32_t& tag, uint32_t& offset); 
};

#endif
