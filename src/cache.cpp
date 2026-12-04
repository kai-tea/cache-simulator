#include "cache.hpp"
#include "simulation.h"
#include "debug_flag.h"
#include "util.hpp"

SC_HAS_PROCESS(CACHE);

// Constructor
CACHE::CACHE(
    sc_module_name name,
    uint8_t mem_cache_levels, 
    uint32_t mem_cacheline_size,
    uint32_t num_lines_l1, uint32_t latency_cache_l1, 
    uint32_t num_lines_l2, uint32_t latency_cache_l2, 
    uint32_t num_lines_l3, uint32_t latency_cache_l3,
    uint8_t mapping_strategy) : 

    sc_module(name), 
    cache_levels(mem_cache_levels), 
    cacheline_size(mem_cacheline_size), 
    l1_cache("l1_cache", cacheline_size, num_lines_l1, latency_cache_l1, mapping_strategy),
    l2_cache("l2_cache", cacheline_size, num_lines_l2, latency_cache_l2, mapping_strategy),
    l3_cache("l3_cache", cacheline_size, num_lines_l3, latency_cache_l3, mapping_strategy) 
{
    // bind ports to submodules and clock
    l1_cache.clk(clk); l2_cache.clk(clk); l3_cache.clk(clk);
    l1_cache.r(l1_r); l2_cache.r(l2_r); l3_cache.r(l3_r);
    l1_cache.w(l1_w); l2_cache.w(l2_w); l3_cache.w(l3_w);
    l1_cache.addr(l1_addr); l2_cache.addr(l2_addr); l3_cache.addr(l3_addr);
    l1_cache.wdata(l1_wdata); l2_cache.wdata(l2_wdata); l3_cache.wdata(l3_wdata);
    l1_cache.ready(l1_ready); l2_cache.ready(l2_ready); l3_cache.ready(l3_ready);
    l1_cache.miss(l1_miss); l2_cache.miss(l2_miss); l3_cache.miss(l3_miss);
    l1_cache.out(l1_out); l2_cache.out(l2_out); l3_cache.out(l3_out);

    reading = false;
    writing = false;
    currentaddr = 0;
    currentvalue = 0;

    mainMemReading = false;
    mainMemWriting = false;

    cache1Writing = false;
    cache2Writing = false;
    cache3Writing = false;

    SC_THREAD(behavior);
    sensitive << clk.pos();
}

// Cache Cycle Function
void CACHE::behavior(){
    while(true){
        wait();
        resetCacheInputAndOutputs();

        // one '.' stands for one cycle
        if (debugEnabled) std::cout << ".";

        if(!checkCacheReady()){
            continue;
        }

        if(r.read() && !reading && !writing){
            startRead(addr.read());
            continue;
        }
        else if(w.read() && !reading && !writing){
            startWrite(addr.read(), wdata.read());
            continue;
        }

        if(reading && !mainMemWriting && !mainMemReading){
            readResultCheck();
        }
        else if(writing && !mainMemWriting && !mainMemReading){
            writeResultCheck();
        }

        if(mem_ready.read() && (mainMemReading || mainMemWriting)){
            checkMemReady();
        }
    }
}

// set signals for (cache) read
void CACHE::cache1readVal(uint32_t address){ l1_r.write(1); l1_addr.write(address); }
void CACHE::cache2readVal(uint32_t address){ l2_r.write(1); l2_addr.write(address); }
void CACHE::cache3readVal(uint32_t address){ l3_r.write(1); l3_addr.write(address); }

// set signals for (cache) write
void CACHE::cache1writeVal(uint32_t address, uint32_t value){ l1_w.write(1); l1_addr.write(address); l1_wdata.write(value); }
void CACHE::cache2writeVal(uint32_t address, uint32_t value){ l2_w.write(1); l2_addr.write(address); l2_wdata.write(value); }
void CACHE::cache3writeVal(uint32_t address, uint32_t value){ l3_w.write(1); l3_addr.write(address); l3_wdata.write(value); }

// set signals for (main memory) read
void CACHE::mainMemwriteVal(uint32_t address, uint32_t value){
    mem_addr.write(address);
    mem_wdata.write(value);
    mem_w.write(true);
    
    if (debugEnabled) std::cout << "MainMemWrite(0x" << std::hex << address << "): 0x" << value << std::dec << std::endl;

    mainMemWriting = true;

    do{
        wait();
        if (debugEnabled) std::cout << "-";
    }while((mem_ready.read()));

    mem_w.write(0);
}

// Memory Miss
void CACHE::memoryMiss(uint32_t address){
    u_int32_t uintAddr = address & ~(cacheline_size - 1);
    u_int32_t endAddr = uintAddr + cacheline_size;

    if(endAddr <= address + 3){
        endAddr += cacheline_size;
    }
    while(uintAddr < endAddr){
        addr_toRead.push(uintAddr);
        uintAddr += 4;
    }

    addr_requesting = addr_toRead.top();
    addr_toRead.pop();
    mem_r.write(true);
    mem_addr.write(addr_requesting);

    if (debugEnabled) std::cout << "MainMemRequest(0x" << std::hex << addr_requesting << ")" << std::dec << std::endl;

    mainMemReading = true;

    do{
        wait();
        if (debugEnabled) std::cout << "-";
    }while((mem_ready.read()));

    mem_r.write(0);
}

// Read funktion wenn input r true ist
void CACHE::startRead(u_int32_t address) {
    if (debugEnabled) 
        std::cout << "StartRead: " << getHex(address) << std::endl;

    currentaddr = address;

    // Cache read aufrufen für all cache
    cache1readVal(address);
    if(cache_levels >= 2){
        cache2readVal(address);}
    if(cache_levels >= 3){
        cache3readVal(address);
    }

    // Status zurücksetzen
    valueMissed = 0;
    reading = true;

    ready.write(0);
    miss.write(0);
}

// Read funktion wenn input w true ist
void CACHE::startWrite(u_int32_t address, u_int32_t value) {
    if (debugEnabled) 
        std::cout << "StartWrite: " << getHex(address) 
                 << ", " << getHexFill(value) << std::endl;

    currentaddr = address;
    currentvalue = value;

    // Cache read aufrufen für all cache, prüfen ob daten existeren
    cache1readVal(address);
    if(cache_levels >= 2){
        cache2readVal(address);}
    if(cache_levels >= 3){
        cache3readVal(address);
    }

    // Status zurücksetzen
    valueMissed = 0;
    writing = true;

    ready.write(0);
    miss.write(0);
}

// Wert direkt in Cache speichern
void CACHE::writeToCache(u_int32_t address, u_int32_t value) {
    if (debugEnabled) std::cout << "    | l1_cache+W(" << getHexFill(address) << "): " << getHexFill(value) << std::endl;

    cache1writeVal(address, value);

    if(cache_levels >= 2){
        if (debugEnabled) std::cout << "    | l2_cache+W(" << getHexFill(address) << "): " << getHexFill(value) << std::endl;

        cache2writeVal(address, value);
    }
    if(cache_levels >= 3){
        if (debugEnabled) std::cout << "    | l3_cache+W(" << getHexFill(address) << "): " << getHexFill(value) << std::endl;

        cache3writeVal(address, value);
    }  
}

// Wert von Hauptspeicher in Cache speichern
void CACHE::checkMemReady(){
    u_int32_t address = addr_requesting;
    u_int32_t value = mem_rdata.read();

    if (debugEnabled) std::cout << "<MainMem-Check>" << std::endl;

    if(mainMemWriting){
        if (debugEnabled) std::cout << "  mainMemReady" << std::endl;

        ready.write(1);

        writing = false;
        mainMemWriting = false;
        return;
    }

    if (debugEnabled) {
        std::cout << "  | FromMainMem(0x" << std::hex << address << "): 0x" << value << std::dec << std::endl;
    }

    // Cache write aufrufen für all cache
    writeToCache(address, value);
    
    if(!addr_toRead.empty()){
        addr_requesting = addr_toRead.top();
        addr_toRead.pop();
        mem_r.write(true);
        mem_addr.write(addr_requesting);

        if (debugEnabled) {
            std::cout << "MainMemRequest(0x" << std::hex << addr_requesting << ")" << std::dec << std::endl;
        }

        do{
            wait();

            if (debugEnabled) std::cout << "-";
        }while((mem_ready.read()));

        mem_r.write(false);
    }
    else{
        mainMemReading = false;

        // block until existing cache levels finish write backs
        cache1Writing = true;
        cache2Writing = (cache_levels >= 2);
        cache3Writing = (cache_levels >= 3);
    }
}

bool CACHE::checkCacheReady(){

    if(!cache1Writing && !cache2Writing && !cache3Writing){
        return true;
    }

    if(cache1Writing && l1_ready.read()){
        cache1Writing = false;
    }
    if(cache_levels >= 2 && cache2Writing && l2_ready.read()){
        cache2Writing = false;
    }
    if(cache_levels >= 3 && cache3Writing && l3_ready.read()){
        cache3Writing = false;
    }
        
    if(!cache1Writing && !cache2Writing && !cache3Writing){
        if (debugEnabled) std::cout << " all cache levels are ready" << std::endl;

        if(reading){
            startRead(currentaddr);
        }
        else if(writing){
            startWrite(currentaddr, currentvalue);
        }
        return false;
    }
    else{
        return false;
    }
}

// Ergebnis von Read Prüfen
void CACHE::readResultCheck(){

    // Check whether the caches are ready, then check the result
    if(l1_ready.read()){
        if(!l1_miss.read()){
            if (debugEnabled) std::cout << "EndRead(NoMiss1): 0x" << std::hex << l1_out.read() << std::dec << std::endl;

            rdata.write(l1_out.read());
            ready.write(1);
            reading = false;
            return;
        }
        else{valueMissed += 1;}
    }

    if(cache_levels >= 2 && l2_ready.read()){
        if(!l2_miss.read()){
            if (debugEnabled) std::cout << "EndRead(NoMiss2): 0x" << std::hex << l2_out.read() << std::dec << std::endl;

            rdata.write(l2_out.read());
            ready.write(1);
            reading = false;
            return;
        }
        else{valueMissed += 1;}
    }

    if(cache_levels >= 3 && l3_ready.read()){
        if(!l3_miss.read()){
            if (debugEnabled) std::cout << "EndRead(NoMiss3): 0x" << std::hex << l3_out.read() << std::dec << std::endl;
            rdata.write(l3_out.read());
            ready.write(1);
            reading = false;
            return;
        }
        else{valueMissed += 1;}
    }

    // If all caches miss, then connect main memory
    if(valueMissed == cache_levels){
        if (debugEnabled) std::cout << "CacheMissR: " << std::endl;
        memoryMiss(currentaddr);
        miss.write(1);
        valueMissed = 0;
    }
}

// Ergebnis von Write Prüfen
void CACHE::writeResultCheck(){

    // Check whether the caches are ready, then check the result
    // If value exists, write to all upper level caches
    if(l1_ready.read()){
        if(!l1_miss.read()){
            if (debugEnabled) std::cout << "l1_cache+W(0x" << std::hex << currentaddr << "): 0x" << currentvalue << std::dec << std::endl;

            cache1writeVal(currentaddr, currentvalue);
            if(cache_levels >= 2){cache2writeVal(currentaddr, currentvalue);}
            if(cache_levels >= 3){cache3writeVal(currentaddr, currentvalue);}

            mainMemwriteVal(currentaddr, currentvalue);
            return;
        }
        else{valueMissed += 1;}
    }

    if(cache_levels >= 2 && l2_ready.read()){
        if(!l2_miss.read()){
            if (debugEnabled) std::cout << "l2_cache+W(0x" << std::hex << currentaddr << "): 0x" << currentvalue << std::dec << std::endl;

            cache2writeVal(currentaddr, currentvalue);
            if(cache_levels >= 3){cache3writeVal(currentaddr, currentvalue);}

            mainMemwriteVal(currentaddr, currentvalue);
            return;
        }
        else{valueMissed += 1;}
    }

    if(cache_levels >= 3 && l3_ready.read()){
        if(!l3_miss.read()){
            if (debugEnabled) std::cout << "l3_cache+W(0x" << std::hex << currentaddr << "): 0x" << currentvalue << std::dec << std::endl;

            cache3writeVal(currentaddr, currentvalue);

            mainMemwriteVal(currentaddr, currentvalue);
            return;
        }
        else{valueMissed += 1;}
    }

    // If all caches miss, then connect main memory
    if(valueMissed == cache_levels){
        if (debugEnabled) std::cout << "CacheMissW: ";
        memoryMiss(currentaddr);
        miss.write(1);
        valueMissed = 0;
    }
}

// Reset Cache Read and Write Signals
void CACHE::resetCacheInputAndOutputs(){
    l1_r.write(false); l2_r.write(false); l3_r.write(false);
    l1_w.write(false); l2_w.write(false); l3_w.write(false); 
}

// Get Cache Values
uint8_t CACHE::getCacheLineContent(uint32_t level, uint32_t lineIndex, uint32_t index){
    if(level == 1)                              return l1_cache.getByte(lineIndex, index);
    else if(level == 2 && cache_levels >= 2)    return l2_cache.getByte(lineIndex, index);
    else if(level == 3 && cache_levels >= 3)    return l3_cache.getByte(lineIndex, index);
    else return 0;
}

// Get Time
uint32_t CACHE::show_time() {
    double seconds = sc_time_stamp().to_seconds();
    return static_cast<uint32_t>(std::round(seconds * 10000));
}

void CACHE::printMap(){
    //std::cout << "Print Cache:" << std::endl;
    std::cout << std::endl; 
    std::cout << "l1_";
    l1_cache.printMap();
    std::cout << "l2_";
    l2_cache.printMap();
    std::cout << "l3_";
    l3_cache.printMap();
}