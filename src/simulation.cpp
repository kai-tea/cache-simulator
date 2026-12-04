#include "simulation.h"
#include "main_memory.hpp"
#include "cache.hpp"
#include "debug_flag.h"
#include "util.hpp" 

#include <systemc>
#include <iomanip>

Result run_simulation(
    uint32_t cycles,
    const char* tracefile,
    uint8_t numCacheLevels,
    uint32_t cachelineSize,
    uint32_t numLinesL1,
    uint32_t numLinesL2,
    uint32_t numLinesL3,
    uint32_t latencyCacheL1,
    uint32_t latencyCacheL2,
    uint32_t latencyCacheL3,
    uint8_t mappingStrategy,
    uint32_t numRequests,
    struct Request* requests
){
    sc_clock clk("clk", 100, SC_US); 

    CACHE cache("cache", 
        numCacheLevels, 
        cachelineSize,
        numLinesL1, latencyCacheL1, 
        numLinesL2, latencyCacheL2, 
        numLinesL3, latencyCacheL3, 
        mappingStrategy 
    );

    MAIN_MEMORY main_mem("main_memory");

    //Test Signals
    sc_signal<uint32_t> addr, wdata;
    sc_signal<bool> r, w;

    sc_signal<bool> mem_ready;
    sc_signal<uint32_t> mem_rdata;

    sc_signal<uint32_t> rdata;
    sc_signal<bool> ready, miss;

    sc_signal<uint32_t> mem_addr, mem_wdata;
    sc_signal<bool> mem_r, mem_w;

    cache.clk(clk); 
    cache.addr(addr);           cache.wdata(wdata);
    cache.r(r);                 cache.w(w);
    cache.mem_ready(mem_ready); cache.mem_rdata(mem_rdata);
    cache.rdata(rdata);        cache.ready(ready); 
    cache.miss(miss); 
    cache.mem_addr(mem_addr);  cache.mem_wdata(mem_wdata); 
    cache.mem_r(mem_r);        cache.mem_w(mem_w); 

    main_mem.clk(clk);
    main_mem.addr(mem_addr);    main_mem.wdata(mem_wdata);
    main_mem.r(mem_r);          main_mem.w(mem_w);
    main_mem.ready(mem_ready); main_mem.rdata(mem_rdata);


    // tracefile setup
    sc_trace_file* tf = nullptr;
    if (tracefile) {
        tf = sc_create_vcd_trace_file(tracefile);
        tf->set_time_unit(1, SC_NS);
        sc_trace(tf, clk,    "clk");
        sc_trace(tf, addr,   "addr");
        sc_trace(tf, wdata,  "wdata");
        sc_trace(tf, r,      "read_enable");
        sc_trace(tf, w,      "write_enable");
        sc_trace(tf, rdata,  "rdata");
        sc_trace(tf, ready,  "ready");
        sc_trace(tf, miss,   "miss");
    }


    sc_start(SC_ZERO_TIME); 
    //sc_start(0, SC_MS);
    uint32_t remainingCycles = cycles;

    Result res = {.cycles = 0, .misses = 0, .hits = 0};

    if (debugEnabled){
        std::cout << "" << std::endl;
        std::cout << "------------------DEBUG------------------" << std::endl;
    }
    
    // Simulation Starts here
    for(int i = 0; i < numRequests; i++){
        Request currentRq = requests[i];
        bool missed = false;
        bool setReadyFalse = false;

        if (debugEnabled) std::cout << "\nRequest " << (i + 1) << "/" << numRequests << ":";

        if(currentRq.w){
            if (debugEnabled) {
                std::cout << " Write Request"
                          << "\n   Address: " << getHex(currentRq.addr) 
                          << "\n   Data:    " << getHexFill(currentRq.data) 
                          << std::endl << std::endl;
            }

            addr.write(currentRq.addr);
            wdata.write(currentRq.data);
            w.write(true);

            // Schrittweise simulieren, bis ready gesetzt ist.
            while (remainingCycles > 0 && (ready.read() == false || !setReadyFalse)){
                sc_start(100, SC_US);
                remainingCycles--;

                if(ready.read() == false){
                    setReadyFalse = true;
                }
                else if(!setReadyFalse){
                    continue;
                }

                if(!missed && miss.read()){
                    missed = true;
                }
            }

            if(remainingCycles <= 0){
                break;
            }
        }
        else {
            if (debugEnabled) {
                std::cout << " Read Request"
                         << "\n   Address: " << getHex(currentRq.addr) 
                         << std::endl << std::endl;
            }
            addr.write(currentRq.addr);
            r.write(true);

            // Schrittweise simulieren, bis ready gesetzt ist.
            while (remainingCycles > 0 && (ready.read() == false || !setReadyFalse)){
                sc_start(100, SC_US);
                remainingCycles--;

                if(ready.read() == false){
                    setReadyFalse = true;
                }
                else if(!setReadyFalse){
                    continue;
                }

                if(!missed && miss.read()){
                    missed = true;
                }
            }

            if(remainingCycles <= 0){
                break;
            }

            currentRq.data = rdata.read();
            if (debugEnabled && !missed) {
                std::cout << "Data Read: " << getHexFill(currentRq.data) 
                         << std::endl;
            }
        }

        if(missed){
            res.misses++;
        }else{
            res.hits++;
        }

        r.write(false); 
        w.write(false); 

        //main_mem.printMap();
        if (debugEnabled) {
            cache.printMap();
        }

        sc_start(SC_ZERO_TIME);
    }

    if (debugEnabled){
        std::cout << "" << std::endl;
        std::cout << "------------------DEBUG------------------" << std::endl;
        std::cout << "" << std::endl;
    }

    // tracefile closing
    if (tf){
        sc_close_vcd_trace_file(tf); 
    }

    res.cycles = cache.show_time();

    return res; 
}

// shouldn't be called
int sc_main(int argc, char* argv[]){
    std::cout << "ERROR" << std::endl ;
    return 1; 
}
