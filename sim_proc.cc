#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <inttypes.h>
#include <vector>
#include <list>
#include <algorithm>
#include <iostream>
#include "sim_proc.h"

using namespace std;

class OutOfOrder {
private:
    proc_params params;
    FILE* trace_fp;
    bool trace_depleted;
    
    uint64_t curr_cycle;
    uint64_t seq_cntr;
    uint64_t rtd_cnt;
    
    rob_entry_t* rob;
    uint32_t rob_top; 
    uint32_t rob_end;  
    uint32_t rob_cnt;
    
    rmt_entry_t* rmt;
    
    list<instruction_t*> iq;
    list<instruction_t*> ex_li;
    
    list<instruction_t*> de_grp;
    list<instruction_t*> rn_grp;
    list<instruction_t*> rr_grp;
    list<instruction_t*> di_grp;
    list<instruction_t*> wb_grp;
    
    void dep(int tag) 
    {
        if(tag == -1) 
        {
            return;
        }
        
        list<instruction_t*>::iterator it;
        instruction_t* instr;
        
        for(it = iq.begin(); it != iq.end(); ++it)
        {
            instr = *it;
            
            if(instr->src1_tag == tag) 
            {
                instr->src1_ready = true;
            }
            
            if(instr->src2_tag == tag) 
            {
                instr->src2_ready = true;
            }
        }
        
        for(it = di_grp.begin(); it != di_grp.end(); ++it)
        {
            instr = *it;
            
            if(instr->src1_tag == tag) 
            {
                instr->src1_ready = true;
            }
            
            if(instr->src2_tag == tag) 
            {
                instr->src2_ready = true;
            }
        }
        
        for(it = rr_grp.begin(); it != rr_grp.end(); ++it)
        {
            instr = *it;
            
            if(instr->src1_tag == tag)
            {
                instr->src1_ready = true;
            }
            
            if(instr->src2_tag == tag)
            {
                instr->src2_ready = true;
            }
        }
    }

public:
    OutOfOrder(uint32_t rob_size, uint32_t iq_size, uint32_t width, FILE* fp) 
    {
        trace_fp = fp;
        trace_depleted = false;
        
        curr_cycle = 0;
        seq_cntr = 0;
        rtd_cnt = 0;
        
        rob_top = 0;
        rob_end = 0;
        rob_cnt = 0;
        
        params.rob_size = rob_size;
        params.iq_size = iq_size;
        params.width = width;
        
        rob = new rob_entry_t[params.rob_size];
        
        uint32_t i;
        for(i = 0; i < params.rob_size; i++) 
        {
            rob[i].valid = false;
            rob[i].ready = false;
        }
        
        rmt = new rmt_entry_t[67];
        
        int j;
        for(j = 0; j < 67; j++) 
        {
            rmt[j].valid = false;
            rmt[j].rob_tag = -1;
        }
    }
    
    ~OutOfOrder() 
    {
        delete[] rob;
        delete[] rmt;
    }
    
    void Retire() 
    {
        uint32_t retired_count;
        retired_count = 0;
        
        while(retired_count < params.width && rob_cnt > 0) 
        {
            bool is_valid;
            bool is_ready;
            
            is_valid = rob[rob_top].valid;
            is_ready = rob[rob_top].ready;
            
            if(!is_valid || !is_ready)
            {
                break;
            }
            
            instruction_t* instr;
            instr = rob[rob_top].instr;
            
            if(instr->rt_start == 0)
            {
                instr->rt_start = curr_cycle;
            }
            
            uint64_t start_time;
            uint64_t duration;
            
            start_time = instr->rt_start;
            duration = curr_cycle - start_time + 1;
            instr->rt_time = duration;
            
            printf("%lu fu{%d} src{%d,%d} dst{%d} ", 
                   instr->seq_no, 
                   instr->op_type, 
                   instr->src1, 
                   instr->src2, 
                   instr->dest);
                   
            printf("FE{%lu,%lu} ", 
                   instr->fe_start, 
                   instr->fe_time);
                   
            printf("DE{%lu,%lu} ", 
                   instr->de_start, 
                   instr->de_time);
                   
            printf("RN{%lu,%lu} ", 
                   instr->rn_start, 
                   instr->rn_time);
                   
            printf("RR{%lu,%lu} ", 
                   instr->rr_start, 
                   instr->rr_time);
                   
            printf("DI{%lu,%lu} ", 
                   instr->di_start, 
                   instr->di_time);
                   
            printf("IS{%lu,%lu} ", 
                   instr->is_start, 
                   instr->is_time);
                   
            printf("EX{%lu,%lu} ", 
                   instr->ex_start, 
                   instr->ex_time);
                   
            printf("WB{%lu,%lu} ", 
                   instr->wb_start, 
                   instr->wb_time);
                   
            printf("RT{%lu,%lu}\n", 
                   instr->rt_start, 
                   instr->rt_time);
            
            if(instr->dest != -1) 
            {
                int dest_reg;
                dest_reg = instr->dest;
                
                bool rmt_valid;
                rmt_valid = rmt[dest_reg].valid;
                
                if(rmt_valid)
                {
                    int rmt_tag;
                    int instr_tag;
                    
                    rmt_tag = rmt[dest_reg].rob_tag;
                    instr_tag = instr->dest_rob_tag;
                    
                    if(rmt_tag == instr_tag)
                    {
                        rmt[dest_reg].valid = false;
                    }
                }
            }
            
            rob[rob_top].valid = false;
            
            rob_top = rob_top + 1;
            rob_top = rob_top % params.rob_size;
            
            rob_cnt = rob_cnt - 1;
            
            rtd_cnt = rtd_cnt + 1;
            retired_count = retired_count + 1;
            
            delete instr;
        }
    }
    
    void Writeback() 
    {
        while(!wb_grp.empty()) 
        {
            instruction_t* instr;
            instr = wb_grp.front();
            wb_grp.pop_front();
            
            instr->wb_start = curr_cycle;
            instr->wb_time = 1;
            
            if(instr->dest_rob_tag != -1)
            {
                int tag;
                tag = instr->dest_rob_tag;
                
                rob[tag].ready = true;
            }
            
            uint64_t next_cycle;
            next_cycle = curr_cycle + 1;
            instr->rt_start = next_cycle;
        }
    }
    
    void Execute() 
    {
        list<instruction_t*>::iterator it;
        it = ex_li.begin();
        
        while(it != ex_li.end()) 
        {
            instruction_t* instr;
            instr = *it;
            
            instr->cycles_cnt = instr->cycles_cnt - 1;
            
            if(instr->cycles_cnt <= 0) 
            {
                uint64_t start_time;
                uint64_t duration;
                
                start_time = instr->ex_start;
                duration = curr_cycle - start_time + 1;
                instr->ex_time = duration;
                
                int tag;
                tag = instr->dest_rob_tag;
                dep(tag);
                
                wb_grp.push_back(instr);
                it = ex_li.erase(it);
            }
            else 
            {
                ++it;
            }
        }
    }
    
    void Issue() 
    {
        uint32_t issued_count;
        issued_count = 0;
        
        list<instruction_t*>::iterator it;
        it = iq.begin();
        
        while(it != iq.end())
        {
            if(issued_count >= params.width)
            {
                break;
            }
            
            instruction_t* instr;
            instr = *it;
            
            bool src1_ready;
            bool src2_ready;
            
            src1_ready = instr->src1_ready;
            src2_ready = instr->src2_ready;
            
            if(src1_ready && src2_ready) 
            {
                uint64_t start_time;
                uint64_t duration;
                
                start_time = instr->is_start;
                duration = curr_cycle - start_time + 1;
                instr->is_time = duration;
                
                uint64_t next_cycle;
                next_cycle = curr_cycle + 1;
                instr->ex_start = next_cycle;
                
                int op_type;
                op_type = instr->op_type;
                
                if(op_type == 0)
                {
                    instr->cycles_cnt = 1;
                }
                else if(op_type == 1) 
                {
                    instr->cycles_cnt = 2;
                }
                else if(op_type == 2) 
                {
                    instr->cycles_cnt = 5;
                }
                else
                {
                    instr->cycles_cnt = 1;
                }
                
                ex_li.push_back(instr);
                it = iq.erase(it);
                
                issued_count = issued_count + 1;
            }
            else 
            {
                ++it;
            }
        }
    }
    
    void Dispatch() 
    {
        bool is_empty;
        is_empty = di_grp.empty();
        
        if(is_empty) 
        {
            return;
        }
        
        uint32_t free_space;
        uint32_t group_size;
        uint32_t current_size;
        uint32_t max_size;
        
        current_size = (uint32_t)iq.size();
        max_size = params.iq_size;
        free_space = max_size - current_size;
        
        group_size = (uint32_t)di_grp.size();
        
        if(free_space >= group_size) 
        {
            while(!di_grp.empty()) 
            {
                instruction_t* instr;
                instr = di_grp.front();
                di_grp.pop_front();
                
                uint64_t start_time;
                uint64_t duration;
                
                start_time = instr->di_start;
                duration = curr_cycle - start_time + 1;
                instr->di_time = duration;
                
                uint64_t next_cycle;
                next_cycle = curr_cycle + 1;
                instr->is_start = next_cycle;
                
                iq.push_back(instr);
            }
        }
    }
    
    void RegRead() 
    {
        bool di_empty;
        bool rr_empty;
        
        di_empty = di_grp.empty();
        rr_empty = rr_grp.empty();
        
        if(!di_empty) 
        {
            return;
        }
        
        if(rr_empty) 
        {
            return;
        }
        
        while(!rr_grp.empty()) 
        {
            instruction_t* instr;
            instr = rr_grp.front();
            
            if(instr->src1_tag != -1) 
            {
                int tag;
                tag = instr->src1_tag;
                
                bool ready;
                ready = rob[tag].ready;
                
                if(ready)
                {
                    instr->src1_ready = true;
                }
            }
            else 
            {
                instr->src1_ready = true;
            }
            
            if(instr->src2_tag != -1) 
            {
                int tag;
                tag = instr->src2_tag;
                
                bool ready;
                ready = rob[tag].ready;
                
                if(ready)
                {
                    instr->src2_ready = true;
                }
            }
            else 
            {
                instr->src2_ready = true;
            }
            
            uint64_t start_time;
            uint64_t duration;
            
            start_time = instr->rr_start;
            duration = curr_cycle - start_time + 1;
            instr->rr_time = duration;
            
            uint64_t next_cycle;
            next_cycle = curr_cycle + 1;
            instr->di_start = next_cycle;
            
            di_grp.push_back(instr);
            rr_grp.pop_front();
        }
    }
    
    void Rename() 
    {
        bool rr_empty;
        bool rn_empty;
        
        rr_empty = rr_grp.empty();
        rn_empty = rn_grp.empty();
        
        if(!rr_empty) 
        {
            return;
        }
        
        if(rn_empty) 
        {
            return;
        }
        
        uint32_t free_space;
        uint32_t group_size;
        uint32_t used_entries;
        
        used_entries = rob_cnt;
        free_space = params.rob_size - used_entries;
        
        group_size = (uint32_t)rn_grp.size();
        
        if(free_space < group_size) 
        {
            return;
        }
        
        while(!rn_grp.empty())
        {
            instruction_t* instr;
            instr = rn_grp.front();
            rn_grp.pop_front();
            
            if(instr->src1 != -1) 
            {
                int reg;
                reg = instr->src1;
                
                bool valid;
                valid = rmt[reg].valid;
                
                if(valid)
                {
                    instr->src1_tag = rmt[reg].rob_tag;
                }
                else
                {
                    instr->src1_tag = -1;
                }
            }
            else
            {
                instr->src1_tag = -1;
            }
            
            if(instr->src2 != -1) 
            {
                int reg;
                reg = instr->src2;
                
                bool valid;
                valid = rmt[reg].valid;
                
                if(valid)
                {
                    instr->src2_tag = rmt[reg].rob_tag;
                }
                else
                {
                    instr->src2_tag = -1;
                }
            }
            else
            {
                instr->src2_tag = -1;
            }
            
            int tag;
            tag = (int)rob_end;
            
            rob[tag].valid = true;
            rob[tag].ready = false;
            
            rob[tag].dest_reg = instr->dest;
            rob[tag].pc = instr->pc;
            rob[tag].seq_no = instr->seq_no;
            rob[tag].instr = instr;
            
            rob_end = rob_end + 1;
            rob_end = rob_end % params.rob_size;
            
            rob_cnt = rob_cnt + 1;
            
            instr->dest_rob_tag = tag;
            
            if(instr->dest != -1)
            {
                int dest_reg;
                dest_reg = instr->dest;
                
                rmt[dest_reg].valid = true;
                rmt[dest_reg].rob_tag = tag;
            }
            
            uint64_t start_time;
            uint64_t duration;
            
            start_time = instr->rn_start;
            duration = curr_cycle - start_time + 1;
            instr->rn_time = duration;
            
            uint64_t next_cycle;
            next_cycle = curr_cycle + 1;
            instr->rr_start = next_cycle;
            
            rr_grp.push_back(instr);
        }
    }
    
    void Decode() 
    {
        bool rn_empty;
        bool de_empty;
        
        rn_empty = rn_grp.empty();
        de_empty = de_grp.empty();
        
        if(!rn_empty) 
        {
            return;
        }
        
        if(de_empty) 
        {
            return;
        }
        
        while(!de_grp.empty()) 
        {
            instruction_t* instr;
            instr = de_grp.front();
            de_grp.pop_front();
            
            uint64_t start_time;
            uint64_t duration;
            
            start_time = instr->de_start;
            duration = curr_cycle - start_time + 1;
            instr->de_time = duration;
            
            uint64_t next_cycle;
            next_cycle = curr_cycle + 1;
            instr->rn_start = next_cycle;
            
            rn_grp.push_back(instr);
        }
    }
    
    void Fetch() 
    {
        bool de_empty;
        de_empty = de_grp.empty();
        
        if(!de_empty) 
        {
            return;
        }
        
        if(trace_depleted) 
        {
            return;
        }
        
        uint32_t i;
        for(i = 0; i < params.width; i++)
        {
            uint64_t pc;
            int op;
            int dst;
            int s1;
            int s2;
            int result;
            
            result = fscanf(trace_fp, "%lx %d %d %d %d", 
                          &pc, &op, &dst, &s1, &s2);
            
            if(result != EOF) 
            {
                instruction_t* instr;
                instr = new instruction_t();
                
                instr->seq_no = seq_cntr;
                seq_cntr = seq_cntr + 1;
                
                instr->pc = pc;
                instr->op_type = op;
                instr->dest = dst;
                instr->src1 = s1;
                instr->src2 = s2;
                
                instr->fe_start = curr_cycle;
                instr->fe_time = 1;
                
                uint64_t next_cycle;
                next_cycle = curr_cycle + 1;
                instr->de_start = next_cycle;
                
                de_grp.push_back(instr);
            }
            else
            {
                trace_depleted = true;
                break;
            }
        }
    }
    
    bool Cycle() 
    {
        bool trace_done;
        bool rob_empty;
        
        trace_done = trace_depleted;
        rob_empty = (rob_cnt == 0);
        
        if(trace_done && rob_empty)
        {
            return false;
        }
        
        curr_cycle = curr_cycle + 1;
        
        return true;
    }
    
    void Run() 
    {
        bool continue_running;
        continue_running = true;
        
        while(continue_running) 
        {
            Retire();
            Writeback();
            Execute();
            Issue();
            Dispatch();
            RegRead();
            Rename();
            Decode();
            Fetch();
            
            continue_running = Cycle();
        }
    }
    
    void PrintStats(const char* trace_filename) 
    {
        printf("# === Simulator Command =========\n");
        
        printf("# ./sim %u %u %u %s\n", 
               params.rob_size, 
               params.iq_size, 
               params.width, 
               trace_filename);
        
        printf("# === Processor Configuration ===\n");
        
        printf("# ROB_SIZE = %u\n", params.rob_size);
        printf("# IQ_SIZE  = %u\n", params.iq_size);
        printf("# WIDTH    = %u\n", params.width);
        
        printf("# === Simulation Results ========\n");
        
        printf("# Dynamic Instruction Count    = %lu\n", rtd_cnt);
        
        uint64_t total_cycles;
        total_cycles = curr_cycle + 1;
        printf("# Cycles                       = %lu\n", total_cycles);
        
        double ipc;
        ipc = (double)rtd_cnt / (double)total_cycles;
        printf("# Instructions Per Cycle (IPC) = %.2f\n", ipc);
    }
};

int main(int argc, char* argv[])
{
    FILE *FP;
    char *trace_file;
    
    if(argc != 5) 
    {
        int num_args;
        num_args = argc - 1;
        
        printf("Error: Wrong number of inputs:%d\n", num_args);
        exit(EXIT_FAILURE);
    }
    
    uint32_t rob_size;
    uint32_t iq_size;
    uint32_t width;
    
    rob_size = strtoul(argv[1], NULL, 10);
    iq_size = strtoul(argv[2], NULL, 10);
    width = strtoul(argv[3], NULL, 10);
    trace_file = argv[4];
    
    FP = fopen(trace_file, "r");
    
    if(FP == NULL) 
    {
        printf("Error: Unable to open file %s\n", trace_file);
        exit(EXIT_FAILURE);
    }
    
    OutOfOrder processor(rob_size, iq_size, width, FP);
    
    processor.Run();
    processor.PrintStats(trace_file);
    
    fclose(FP);
    
    return 0;
}