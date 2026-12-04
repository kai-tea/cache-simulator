#include "csv_parsing.h"
#include "debug_flag.h"

#include <string.h>
#include <stdio.h>
#include <sys/stat.h>
#include <errno.h>
#include <stdlib.h>

int count_lines(const char* filename){
    FILE *fp = fopen(filename, "r");
    if (!fp) {
        fprintf(stderr, "Error opening '%s': %s\n", filename, strerror(errno));
        return -1;
    }

    int count = 0; 

    // a lines should not be larger than 256 charrs
    char line[256]; 
    while (fgets(line, sizeof(line), fp)) {
        count++;
    }
    if (ferror(fp)) {
        fprintf(stderr, "Error reading '%s'\n", filename);
        fclose(fp);
        return -1;
    }
    fclose(fp);
    return count;
}

FILE *validate_and_open(const char* filename){
    FILE *file_ptr = fopen(filename, "r");

    // open and save to file_ptr
    if (!file_ptr){
        fprintf(stderr, "Error opening '%s': %s\n", filename, strerror(errno));
        return NULL;
    }

    struct stat statbuf;
    // check for non-regular and non-empty file
    if (fstat(fileno(file_ptr), &statbuf) != 0){
        fprintf(stderr, "Error stating '%s': %s\n", filename, strerror((errno)));
        fclose(file_ptr);
        return NULL;
    }
    if (!S_ISREG(statbuf.st_mode) || statbuf.st_size <= 0){
        fprintf(stderr, "Error: '%s' is not a non-empty regular file\n", filename);
        fclose(file_ptr);
        return NULL;
    }

    // fgets stops when header gets larger than 32 chars
    // reads and saves the first line of the file to header_line[]
    char header_line[32];
    if (!fgets(header_line, sizeof(header_line), file_ptr)){
        fprintf(stderr, "Error reading header from '%s'\n", filename);
        fclose(file_ptr);
        return NULL;
    }

    // strips and makes header_line comparable to valid_header
    header_line[strcspn(header_line, "\r\n")] = '\0'; 

    const char* valid_header = "Type,Address,Data"; 
    if (strcmp(header_line, valid_header) != 0) {
        fprintf(stderr, "Error: invalid CSV header in '%s'\n"
            "expected: %s\n"
            "but got: %s\n", 
            filename, valid_header, header_line); 
        fclose(file_ptr); 
        return NULL; 
    }

    return file_ptr;
}

int convert_uint32(const char* c, uint32_t* u){
    errno = 0; 
    char* endptr; 

    int base; 
    if (c[0] == '0' && c[1] == 'x'){
        base = 16; 
    }
    else {
        base = 10; 
    }

    unsigned long val = strtoul(c, &endptr, base); 

    if (endptr == c || *endptr != '\0') {
        fprintf(stderr, "%s could not be converted to unsigned\n", c);
        return 1;
    } 
    else if (errno == ERANGE || val > UINT32_MAX){
        fprintf(stderr, "number doesn't fit into uint32_t\n");
        return 1;
    }

    *u = (uint32_t) val; 

    return 0;
}

int parse_csv(const char* input_file, struct Request** requests_result) {
    FILE* file_ptr = validate_and_open(input_file);
    if (!file_ptr) {
        return -1; 
    }

    int lines_count = count_lines(input_file) - 1; // skip header
    if (lines_count < 1){
        fprintf(stderr, "Error: '%s' only contains header\n", input_file); 
        fclose(file_ptr); 
        return -1; 
    }

    // returns -1 when error occurs and number of reqs otherwise
    struct Request* requests = malloc((lines_count) * sizeof(struct Request));
    if (!requests){
        fprintf(stderr, "Error allocating memory\n"); 
        free(requests); 
        fclose(file_ptr); 
        return -1; 
    }

    // line should not be larger than 256 chars
    char line[256];  
    size_t req_index = 0; 
    size_t line_index = 1; // skip header

    while (fgets(line, sizeof(line), file_ptr)) {
        line_index++; 
        // strip line
        line[strcspn(line, "\r\n")] = '\0';

        // split into three fields with strsep to detect empty fields ""
        char *ptr     = line;
        char *f_type  = strsep(&ptr, ",");
        char *f_addr  = strsep(&ptr, ",");
        char *f_data  = strsep(&ptr, ",");
        char *f_other = strsep(&ptr, ",");

        if (!f_type || !f_addr || !f_data) {
            fprintf(stderr, "Error: line %zu has too few columns\n", line_index);
            free(requests);
            fclose(file_ptr);
            return -1;
        }
        if (f_other) {
            fprintf(stderr, "Error: line %zu has too many columns\n", line_index);
            free(requests);
            fclose(file_ptr);
            return -1;
        }

        struct Request* req = &requests[req_index];

        if (strcmp(f_type, "W") == 0) {
            // writes must supply non-empty data
            if (f_data[0] == '\0') {
                fprintf(stderr, "Error: 'W' operation missing data (line %zu)\n", line_index);
                free(requests);
                fclose(file_ptr);
                return -1;
            }
            if (convert_uint32(f_data, &req->data) != 0) {
                free(requests);
                fclose(file_ptr);
                return -1;
            }
            req->w = 1;
        }
        else if (strcmp(f_type, "R") == 0) {
            // reads must have empty data
            if (f_data[0] != '\0') {
                fprintf(stderr, "Error: 'R' operation should not contain data (line %zu)\n", line_index);
                free(requests);
                fclose(file_ptr);
                return -1;
            }
            req->w = 0;
            req->data = 0;
        }
        else {
            fprintf(stderr, "Error: invalid operation type '%s' (line %zu)\n", f_type, line_index);
            free(requests);
            fclose(file_ptr);
            return -1;
        }

        if (convert_uint32(f_addr, &req->addr) != 0) {
            fprintf(stderr, "Error: invalid address '%s' (line %zu)\n", f_addr, line_index);
            free(requests);
            fclose(file_ptr);
            return -1;
        }

        if (debugEnabled){
            if (req->w){
                printf("Type: W, Addr: %u, Data: %u\n", req->addr, req->data);
            } else {
                printf("Type: R, Addr: %u, Data: -\n", req->addr);
            }
        }

        req_index++; 
    }

    fclose(file_ptr);

    *requests_result = requests; 

    return (int) req_index; 
}