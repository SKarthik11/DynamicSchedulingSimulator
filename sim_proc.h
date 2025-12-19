#ifndef SIM_PROC_H
#define SIM_PROC_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <inttypes.h>
#include <iostream>
#include <algorithm>

using namespace std;

typedef struct proc_params{
    uint32_t rob_size;
    uint32_t iq_size;
    uint32_t width;
}proc_params;

typedef struct instruction {
    uint64_t seq_no;
    uint64_t pc;
    int op_type;
    int dest;
    int src1;
    int src2;
    
    int dest_rob_tag;
    int src1_tag;
    int src2_tag;
    bool src1_ready;
    bool src2_ready;

    uint64_t fe_start; 
    uint64_t fe_time;
    uint64_t de_start; 
    uint64_t de_time;
    uint64_t rn_start; 
    uint64_t rn_time;
    uint64_t rr_start; 
    uint64_t rr_time;
    uint64_t di_start; 
    uint64_t di_time;
    uint64_t is_start; 
    uint64_t is_time;
    uint64_t ex_start; 
    uint64_t ex_time;
    uint64_t wb_start; 
    uint64_t wb_time;
    uint64_t rt_start; 
    uint64_t rt_time;

    int cycles_cnt;

    instruction() {
        src1_tag = -1;
        src2_tag = -1;
        src1_ready = false;
        src2_ready = false;
        dest_rob_tag = -1;
        cycles_cnt = 0;

        fe_start = 0; 
        fe_time = 0;
        de_start = 0; 
        de_time = 0;
        rn_start = 0; 
        rn_time = 0;
        rr_start = 0; 
        rr_time = 0;
        di_start = 0; 
        di_time = 0;
        is_start = 0; 
        is_time = 0;
        ex_start = 0; 
        ex_time = 0;
        wb_start = 0; 
        wb_time = 0;
        rt_start = 0; 
        rt_time = 0;
    }
} instruction_t;

typedef struct rob_entry {
    bool valid;
    bool ready;
    int dest_reg;
    uint64_t pc;
    uint64_t seq_no;
    instruction_t* instr;
} rob_entry_t;

typedef struct rmt_entry {
    bool valid;
    int rob_tag;
} rmt_entry_t;

#endif