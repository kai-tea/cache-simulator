#include "cacheStorage.hpp"
#include "debug_flag.h"
#include <cmath>
#include <iomanip>

SC_HAS_PROCESS(CACHE_STORAGE); 

CACHE_STORAGE::CACHE_STORAGE(
    sc_module_name name, 
    uint32_t cacheline_size,
    uint32_t num_lines,
    uint32_t latency, 
    uint8_t mapping_strategy) 
    
    : sc_module(name), 
    cacheline_size(cacheline_size), 
    num_lines(num_lines),
    latency(latency),
    mapping_strategy(mapping_strategy)
{
    SC_THREAD(behavior); 
    sensitive << clk.pos(); 
}


void CACHE_STORAGE::behavior() {
    while (true) {
        wait();
        ready.write(false);
        miss.write(false);
        if (r.read ()|| w.read()){
            startOperation();
        }
    }
}

void CACHE_STORAGE::startOperation(){
    if(r.read()){
        readData(addr.read());
    }
    if(w.read()){
        writeData(addr.read(), wdata.read());
    }
}

void CACHE_STORAGE::readData(uint32_t address){

    bool missed;
    uint32_t result = get(address, missed);

    // Simulate Latency
    for(int i = 0; i < latency;){
        wait();
        // If new Operation is requested, then result of last read is not needed
        // (Likely Value is found in another Cache)
        if(r.read()){
            // Restart Read without Recursion

            result = get(addr.read(), missed);
            i = 0;
        }
        else if(w.read()){
            // Abort and Write Data
            uint32_t tag;
            uint32_t offset;
            
            writeData(addr.read(), wdata.read());
            return;
        }
        else{
            i++;
        }
    }

    // Return result if Uninterrupted
    miss.write(missed);
    out.write(result);
    ready.write(true);
}

void CACHE_STORAGE::writeData(uint32_t address, uint32_t val){

    uint32_t tag;
    uint32_t offset;
    decodeAddress(address, tag, offset);

    // If Cacheline isn't found make new Entry
    // Writes uses read first to ensure availability, so the address is only absent on mainMemory writes.
    // These are aligned so always at most one Cacheline is created.
    auto entry = Cache_Entries.find(tag);
    if(entry == Cache_Entries.end()){
        // Cache Block not found
        newCachelineLRU(tag);
    }

    // Then set the value
    set(address, val);
    
    for(int i = 0; i < latency; i++){
        wait();
    }
    ready.write(true);
}

uint32_t CACHE_STORAGE::get(uint32_t address, bool& missed){
    uint32_t result = 0;

    uint32_t currentTag;
    uint32_t currentOffset;

    for (int i = 0; i < 4; i++) {
        decodeAddress(address + i, currentTag, currentOffset);

        auto entry = Cache_Entries.find(currentTag);
        if(entry == Cache_Entries.end()){
            // Cache Block not found
            // Set missed to true
            missed = true;
            return 0;
        }

        // Otherwise get Entry from Cache
        const std::vector<uint8_t>& data = entry -> second.data;
        uint8_t value = 0;
        value = data[currentOffset];
        
        result |= value << (i * 8);
    
        // Update LRU timestamp for current byte
        u_int32_t& time = entry -> second.lastUsed;
        time = timeCounter;
        timeCounter++;
    }

    missed = false;
    return result;
}

// This function is not meant to be called without the Cachelines available
void CACHE_STORAGE::set(uint32_t address, uint32_t val){

    uint32_t currentTag;
    uint32_t currentOffset;
    
    // Write data
    for (int i = 0; i < 4; i++) {
        decodeAddress(address + i, currentTag, currentOffset);

        auto entry = Cache_Entries.find(currentTag);
        std::vector<uint8_t>& data = entry -> second.data;

        data[currentOffset] = (val >> (i * 8)) & 0xFF;
    
        // Update LRU timestamp for current byte
        u_int32_t& time = entry -> second.lastUsed;
        time = timeCounter;
        timeCounter++;
    }

    return;
}

void CACHE_STORAGE::newCachelineLRU(uint32_t tag){

    // Direct mapped
    if(mapping_strategy == 0){
        uint32_t modulo = tag % num_lines;

        // Remove entry with the same modulo
        for (const auto& map : Cache_Entries) {
            if(map.first % num_lines == modulo){
                Cache_Entries.erase(map.first);
                break;
            }
        }

        // Create new entry
        // Value and LastUsed are updated in Set Function
        CacheLine line;
        line.data.resize(cacheline_size);
        Cache_Entries[tag] = line;
    }
    // Fully Associative
    else{
        uint32_t oldest = -1;
        uint32_t oldestTag = 0;

        // Check if Cache is full
        if(Cache_Entries.size() == num_lines){
            // Remove oldest entry
            for (const auto& map : Cache_Entries) {
                if(map.second.lastUsed < oldest){
                    oldest = map.second.lastUsed;
                    oldestTag = map.first;
                }
            }
            
            Cache_Entries.erase(oldestTag);
        }

        // Create new entry
        // Value and LastUsed are updated in Set Function
        CacheLine line;
        line.data.resize(cacheline_size);
        Cache_Entries[tag] = line;
    }
    
}

uint8_t CACHE_STORAGE::getByte(uint32_t lineIndex, uint32_t index){
    auto entry = Cache_Entries.find(lineIndex);
    if(entry != Cache_Entries.end()){
        const std::vector<uint8_t>& data = entry -> second.data;
        if(index < data.size()){
            return data[index];
        }
    }
    return 0;
}

void CACHE_STORAGE::decodeAddress(uint32_t address, uint32_t& tag, uint32_t& offset){
    uint32_t offsetBits = log2(cacheline_size);

    offset = address & (cacheline_size-1);
    tag = address >> offsetBits;
}

// function for debugging
void CACHE_STORAGE::printMap(){
    if (!debugEnabled) return;

    // prints out the data for every existing cache line in Cache_Entries 
    std::cout << "Cache Contents:\n";
    for (auto it = Cache_Entries.begin(); it != Cache_Entries.end(); ++it) {
        uint32_t addr = it->first;
        auto& L = it->second;

        std::cout 
            << "    Tag: 0x" << std::hex << addr << std::dec
            << ", Timestamp: " << L.lastUsed 
            << ", Data: [";

        // print out the data bytewise of current entry in hex 
        for (size_t i = 0; i < L.data.size(); ++i) {
            int b = static_cast<int>(L.data[i]);
            if (b < 16) std::cout << '0';
            std::cout << std::hex << b << std::dec;
            if (i + 1 < L.data.size()) std::cout << ',';
        }

        std::cout << "]\n";
    }
}

