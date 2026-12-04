#ifndef CSV_PARSING_H
#define CSV_PARSING_H

#include "simulation.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {  // C linkage for parse_csv so it can compile
#endif

int parse_csv(const char* input_file, struct Request** requests_result);

#ifdef __cplusplus
} 
#endif

#endif //CSV_PARSING_H