#ifndef __TYPES_H__
#define __TYPES_H__

#include <stdio.h>
#include <stdlib.h>
#include <json-c/json.h>


typedef json_object Json;

typedef struct process {
    int pid; 
    int arrival_time; // time to enqueue to Ready Queue
    int execution_time;
    int execution_remain_time;

    /* For Aging */
    int last_enq_time;
    double priority;

    /*For logging*/
    int proc_start_time;
    int proc_end_time;
}Process;

typedef struct __node {
    Process proc;
    struct __node *next;
}Node;

#endif
