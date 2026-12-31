#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <unistd.h>
#include <string.h>
#include <ctype.h>

#include "simulation.h"
#include "common.h"
#include "schedule.h"

extern int policy;
extern int current_time;
    

void print_queue(Node *head)
{
    if(head == NULL){
        return;
    }
    Node* cur_job = head;
    
    while(1){
        printf("%d %d %d\n", cur_job->proc.pid,
        cur_job->proc.arrival_time, cur_job->proc.execution_time);
        if(cur_job->next == NULL){
            break;
        }else{    
            cur_job = cur_job->next;
        }   
    }
}

void print_proc_info(Process *process)
{
    printf("Pid: %d \n \
            Arrival Time: %d\n \
            Execution Time: %d\n \
            Remain Time:  %d\n", process->pid, process->arrival_time, 
            process->execution_time, process->execution_remain_time);
}

void log_proc(Process *process)
{
    printf("Pid %d Start %d End %d Remain : %d\n", process->pid, process->proc_start_time, process->proc_end_time, process->execution_remain_time);
}

bool simulation_finish()
{
    if(queue_is_empty(job_queue_head) && queue_is_empty(ready_queue_head) && !running_proc_exist()){
        return true;
    }else{
        return false;
    }

}

void run_simulator()
{
    Process *prev_proc = NULL;
    while(1){
        current_time += 1;
        if(simulation_finish()){
            printf("Simulation Finished\n");
            break;
        }

        schedule();

        if(running_proc_exist()){
            if(running_process_done()){
                running_process->proc_end_time = current_time;
                
                destroy_process();
            }                
        }

        
        if(!running_proc_exist()){
            if(!queue_is_empty(ready_queue_head)){
                start_process(get_next_running_process());
                running_process->proc_start_time = current_time;
            }
            
        }

        if(prev_proc != running_process){
            if(prev_proc != NULL){
                log_proc(prev_proc);
            }
            prev_proc = running_process;
        }

        decrease_running_process_remain_time();
    }
}

void s_tolower(char *str)
{
    for(int i = 0; str[i]; i++){
        str[i] = tolower(str[i]);
    }
}

int main(int argc, char *argv[]) {
    
    char *policy_s = NULL;
    char *input_file_name = NULL;
    int opt;

    // getopt를 사용하여 옵션 파싱
    while ((opt = getopt(argc, argv, "p:f:")) != -1) {
        switch (opt) {
            case 'p':
                policy_s = optarg;
                break;
            case 'f':
                input_file_name = optarg;
                break;
            default:
                fprintf(stderr, "Usage: %s -p <policy> -f <input file>\n", argv[0]);
                return 1;
        }
    }

    // 필수 옵션 확인
    if (!policy_s || !input_file_name) {
        fprintf(stderr, "Usage: %s -p <policy> -f <input file>>n", argv[0]);
        return 1;
    }


    s_tolower(policy_s);
    if(strcmp(policy_s, "fifo") == 0){
        policy = FIFO_D;
    }
    else if(strcmp(policy_s, "sjf") == 0){
        policy = SJF_D;
    }
    else if(strcmp(policy_s, "stcf") == 0){
        policy = STCF_D;
    }
    else if(strcmp(policy_s, "aging") == 0){
        policy = AGING_D;
    }
    
    else{
        printf("Wrong policy name!\n");
        printf("Proper policy name list as follows : FIFO, SJF, STCF, AGING\n");
        return 1;
    }

    printf("=============PA2 Simulator Start=============\n");
    printf("Input file: %s\n", input_file_name);
    init(input_file_name);

    run_simulator();

    free_node_pool();
    
    
    
    return 0;
}

