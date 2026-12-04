// adjusted MAIN_MEMORY from the tutorial

#include "main_memory.hpp"
#include "debug_flag.h"

SC_HAS_PROCESS(MAIN_MEMORY); 

MAIN_MEMORY::MAIN_MEMORY( sc_module_name name) : sc_module(name) {

    SC_THREAD(behavior);
    sensitive << clk.pos();
}

void MAIN_MEMORY::behavior(){

    while (true){
        wait();

        if (r.read()){
            doRead();
        }
        if (w.read()){
            doWrite();
        }
    }
}

void MAIN_MEMORY::doRead(){
    wait(LATENCY);
    
    uint32_t address = addr.read();
    bool isInitialized = false;
    
    // debug: check if all 4 bytes are initialized
    if (debugEnabled){
        for (int i = 0; i < 4; i++) {
            if (memory.find(address + i) != memory.end()) {
                isInitialized = true;
                break;
            }
        }
    }
    
    if (debugEnabled && !isInitialized) {
        // debug: create random data if address is uninitialized
        uint32_t randomValue = getRandomData();
        set(address, randomValue);
        rdata.write(randomValue);
    } else {
        // normal read 
        rdata.write(get(address));
    }
    
    ready.write(true);
    wait();
    ready.write(false);
}

void MAIN_MEMORY::doWrite(){
    ready.write(false);
    set(addr.read(), wdata.read());

    for (int i = 0; i < LATENCY; i++){
        wait();
    }
    ready.write(true);
}

uint32_t MAIN_MEMORY::get(uint32_t address){
    uint32_t result = 0;

    for (int i = 0; i < 4; i++){
        uint8_t value = 0;
        if (memory.find(address + i) != memory.end()){
            value = memory[address + i];
        }
        result |= value << (i * 8);
    }

    return result;
}

void MAIN_MEMORY::set(uint32_t address, uint32_t value){
    for (int i = 0; i < 4; i++){
        memory[address + i] = (value >> (i * 8)) & 0xFF;
        if (address + i == UINT32_MAX){
            break;
        }
    }
}

uint32_t MAIN_MEMORY::getRandomData() {
    return dist(rng);
}

// function for debugging
void MAIN_MEMORY::printMap() {
    for (const auto& entry : memory) {
        std::cout << "Key: " << entry.first << ", Value: " << static_cast<uint32_t>(entry.second) << '\n';
    }
}