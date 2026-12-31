#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "schedule.h"
#include "common.h"

Process *running_process = NULL;

int policy = 0;
int current_time = 0;

bool job_is_arrived(int current_time)
{
    if(job_queue_head->proc.arrival_time <= current_time){
        return 1;
    }else{
        return 0;
    }
}

void schedule(void)
{
    switch(policy){
    case FIFO_D:
        FIFO();
        break;
    case SJF_D:         // Non-Preemptive SJF
        SJF();
        break;
    case STCF_D:        // Shortest Time-to-Completion First
        STCF();
        break;
    case AGING_D:          // Preemptive FIFO + AGING
        AGING();
        break;
    default:
        break;
    }
}

void start_process(Process* next_running_process)
{ 
    running_process = next_running_process;
    //printf("Current Running Process %d\n", running_process->pid);
}

void destroy_process()
{
    running_process = NULL;
}

Process *get_next_running_process()
{
    Process * proc = &(ready_queue_head->proc);
    return_node_to_pool(pop_from_queue(&ready_queue_head));

    return proc;
}

bool running_proc_exist()
{
    if(running_process != NULL){
        return true;
    }else{
        return false;
    }
}

bool running_process_done()
{
    if(running_process->execution_remain_time == 0){
        return true;
    }else{
        return false;
    }
}

void decrease_running_process_remain_time()
{
    if(running_process != NULL){
        running_process->execution_remain_time -= 1;
    }
}

Node *preempt()
{
    Node *preempted = NULL;

    preempted = get_node_from_pool();
    running_process->proc_end_time = current_time;
    preempted->proc = *running_process;
    running_process = NULL;

    return preempted;
}
