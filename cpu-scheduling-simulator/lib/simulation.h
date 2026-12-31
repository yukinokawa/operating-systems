#ifndef __SIMULATION_H__
#define __SIMULATION_H__

#include <stdio.h>
#include <stdlib.h>
#include "types.h"

void init(char *input_file_name);

void run_simulator();

bool simulation_finish();

void print_proc_info(Process *process);

void log_proc(Process *proc);

void print_queue(Node *head);

#endif
