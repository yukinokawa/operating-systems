#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <limits.h>
#include "policy.h"
#include "schedule.h"
#include "simulation.h"


// Aging constants
#define AGING_A 10
#define AGING_B 5


void FIFO(){
    if(!queue_is_empty(job_queue_head) && job_is_arrived(current_time)){
        Node* arriveJob = pop_from_queue(&job_queue_head);
        push_to_queue(&ready_queue_head, arriveJob);
    }
}



static void insert_sort_time(Node* entry){
    if(entry == NULL) return;

    if(ready_queue_head == NULL || ready_queue_head -> proc.execution_remain_time > entry -> proc.execution_remain_time){
        entry -> next = ready_queue_head;
        ready_queue_head = entry;
        return;
    }
    
    Node* current = ready_queue_head;
    while(current -> next != NULL && current -> next -> proc.execution_remain_time <= entry -> proc.execution_remain_time){
        current = current -> next;
    }
    entry -> next = current -> next;
    current -> next = entry;
}



void SJF(){
    while(!queue_is_empty(job_queue_head) && job_is_arrived(current_time)){
        Node* arriveJob = pop_from_queue(&job_queue_head);
        arriveJob -> proc.last_enq_time = current_time;
        insert_sort_time(arriveJob); 
    }
}



void STCF(){
    while(!queue_is_empty(job_queue_head) && job_is_arrived(current_time)){
        Node* arriveJob = pop_from_queue(&job_queue_head);
        arriveJob -> proc.last_enq_time = current_time;
        insert_sort_time(arriveJob); 
    }

    if(running_proc_exist() && !queue_is_empty(ready_queue_head)){
        if(ready_queue_head -> proc.execution_remain_time < running_process -> execution_remain_time){
            Node* preempted = preempt();
            preempted -> proc.last_enq_time = current_time;
            insert_sort_time(preempted);
        }
    }
}



// Priority calculation
int waiting_stint_now(const Process* p, int now) {
    int w = now - p->last_enq_time; 
    return (w < 0) ? 0 : w;
}



double compute_priority(const Process* p, int now, bool is_running) {
    int w = is_running ? 0 : waiting_stint_now(p, now);
    int r = p->execution_remain_time;
    return (double)AGING_A * (double)w - (double)AGING_B * (double)r;
}



static void insert_sort_priority(Node* entry) {
    if(entry == NULL) return;

    double entryprior = compute_priority(&entry -> proc, current_time, false);    

    if(ready_queue_head == NULL || entryprior > compute_priority(&ready_queue_head -> proc, current_time, false) ||
        (entryprior == compute_priority(&ready_queue_head -> proc, current_time, false) && entry -> proc.pid < ready_queue_head -> proc.pid)){
        entry -> next = ready_queue_head;
        ready_queue_head = entry;
        return;
    }

    Node* current = ready_queue_head;
    while(current -> next != NULL){
        double nextprior = compute_priority(&current -> next -> proc, current_time, false);
        if(entryprior > nextprior || (entryprior == nextprior && entry -> proc.pid < current -> next -> proc.pid)){
            break;
        }
        current = current -> next;
    }
    entry -> next = current -> next;
    current -> next = entry;
}



void AGING(){
    while(!queue_is_empty(job_queue_head) && job_is_arrived(current_time)){
        Node* arriveJob = pop_from_queue(&job_queue_head);
        arriveJob -> proc.last_enq_time = current_time;
        insert_sort_priority(arriveJob);
    }

    if(queue_is_empty(ready_queue_head)) return;

    Node* best = ready_queue_head;
    Node* bestprev = NULL;
    Node* current = ready_queue_head -> next;
    Node* prev = ready_queue_head;

    double bestprior = compute_priority(&best -> proc, current_time, false);
    while(current != NULL){
        double curprior = compute_priority(&current -> proc, current_time, false);

        if(curprior > bestprior ||
          (curprior == bestprior && current -> proc.pid < best -> proc.pid)){
            best = current;
            bestprev = prev;
            bestprior = curprior;
        }
        prev = current;
        current = current -> next;
    }

    bool should_preempt = false;
    if(running_proc_exist()){
        double runprior = compute_priority(running_process, current_time, true);

        if(bestprior > runprior){
            should_preempt = true;
        }

        if(should_preempt){
            Node* preempted = preempt();
            if(preempted != NULL && preempted -> proc.execution_remain_time > 0){
                preempted -> proc.last_enq_time = current_time;
                insert_sort_priority(preempted);
            }
            else if(preempted != NULL){
                // Already finished: give the node back to the pool
                return_node_to_pool(preempted);
            }
        }
    }

    if(bestprev != NULL){
        bestprev -> next = best -> next;
        best -> next = ready_queue_head;
        ready_queue_head = best;
    }
}
