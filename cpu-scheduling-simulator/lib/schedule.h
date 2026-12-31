#ifndef __SCHEDULE_H__
#define __SCHEDULE_H__

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "types.h"
#include "policy.h"

#define POLICY 2
#define FIFO_D 1
#define SJF_D 2
#define STCF_D 3
#define AGING_D 4

extern Process* running_process;
extern int policy;
extern int current_time;

bool job_is_arrived(int current_time);

bool running_proc_exist();

void start_process(Process* next_running_process);

Process *get_next_running_process();

void destroy_process();

bool running_process_done();

void decrease_running_process_remain_time();

void schedule(void);

void insert_job_after(Node *position, Node *entry);

Node *preempt();

#endif
