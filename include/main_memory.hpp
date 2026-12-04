// adjusted MAIN_MEMORY from the tutorial

#ifndef MAIN_MEMORY_HPP
#define MAIN_MEMORY_HPP

#include <systemc>
#include <map>
#include <random>

using namespace sc_core;

#define LATENCY 100

SC_MODULE(MAIN_MEMORY) {
public: 
  sc_in<bool>       clk;
  sc_in<uint32_t>   addr;
  sc_in<uint32_t>   wdata;
  sc_in<bool>       r;
  sc_in<bool>       w;

  sc_out<uint32_t>  rdata;
  sc_out<bool>      ready;

  MAIN_MEMORY(sc_module_name name); 

  void printMap();

private: 
  uint32_t cacheline_size;
  std::map<uint32_t, uint8_t> memory;
  std::mt19937 rng;  // Random number generator
  std::uniform_int_distribution<uint32_t> dist;

  void behavior(); 
  void doRead(); 
  void doWrite(); 
  uint32_t get(uint32_t address); 
  void set(uint32_t address, uint32_t value);
  uint32_t getRandomData();  // helper function for debugging/testing
}; 

#endif // MAIN_MEMORY_HPP