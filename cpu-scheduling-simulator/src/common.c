#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

#include "common.h"

#define MAX_JOB_NUM 200

Node *node_pool_head;
Node *job_queue_head;
Node *ready_queue_head;

void init(char *input_file_name)
{
    int total_num_of_jobs = 0;
    Json *parsed_json = parse_json(input_file_name, &total_num_of_jobs);
    
    create_node_pool(MAX_JOB_NUM);

    create_job_queue(parsed_json, total_num_of_jobs);

    json_object_put(parsed_json); 
}


Json *parse_json(char *input_file_name, int *total_num_of_jobs)
{
    FILE *fp = fopen(input_file_name, "r");
    if (!fp) {
        exit(0);
    }

    fseek(fp, 0, SEEK_END);
    long filesize = ftell(fp);
    rewind(fp);

    char *json_string = (char *)malloc(filesize + 1);
    if (!json_string) {
        fclose(fp);
        exit(0);
    }

    fread(json_string, 1, filesize, fp);
    json_string[filesize] = '\0';
    fclose(fp);
    
    Json *parsed_json = json_tokener_parse(json_string);
    free(json_string);

    if (!parsed_json) {
        fprintf(stderr, "JSON pasring fail\n");
        exit(0);
    }

    *total_num_of_jobs = json_object_array_length(parsed_json);

    return parsed_json;
}


void create_node_pool(int max_job_num)
{
    Node *node_pool_tail = NULL;
    for(int i = 0; i < max_job_num; i++){
        Node *node_entry = (Node*)malloc(sizeof(Node));
        node_entry->next = NULL;
        if(node_pool_head == NULL){
            node_pool_head = node_entry;
            node_pool_tail = node_entry;
        }else{
            node_pool_tail->next = node_entry;
            node_pool_tail = node_pool_tail->next;
        }
    }
}


Node *get_node_from_pool()
{
	if(node_pool_head == NULL){
		printf("Node pool is empty.\n");
	}

    Node *new_node = node_pool_head;

    if(node_pool_head->next != NULL){
        node_pool_head = node_pool_head->next;
    }else{
        printf("Error : Not enough nodes in the node pool. Are you freeing nodes?\n");
        exit(0);
    }

    new_node->next = NULL;

    return new_node;
}


void return_node_to_pool(Node *returned_node)
{
    Node *last_node = node_pool_head;
    
    while(last_node->next != NULL){
        last_node = last_node->next;
    }
    returned_node->next = NULL;
    last_node->next = returned_node;
    last_node = last_node->next;
}


void free_node_pool()
{
    Node *current_node = node_pool_head;
    while(current_node->next != NULL){
        Node *tmp = current_node;
        current_node = tmp->next;
        free(tmp);
    }
    free(current_node);
}


void create_job_queue(Json *parsed_json, int total_num_of_jobs)
{
    Node *job_queue_tail;
    
    for (int i = 0; i < total_num_of_jobs; i++) {
        Node *new_job = get_node_from_pool();
        struct json_object *process_obj = json_object_array_get_idx(parsed_json, i);

        struct json_object *pid, *arrival_time, *execution_time;
        json_object_object_get_ex(process_obj, "pid", &pid);
        json_object_object_get_ex(process_obj, "arrival_time", &arrival_time);
        json_object_object_get_ex(process_obj, "execution_time", &execution_time);

        
        new_job->proc.pid = json_object_get_int(pid);
        new_job->proc.arrival_time = json_object_get_int(arrival_time);
        new_job->proc.execution_time = json_object_get_int(execution_time);
        new_job->proc.execution_remain_time = new_job->proc.execution_time;
        new_job->next = NULL;
        if(job_queue_head == NULL){
            job_queue_head = new_job;
            job_queue_tail = new_job;
        }else{
            job_queue_tail->next = new_job;
            job_queue_tail = job_queue_tail->next;
        }
    }
}


bool queue_is_empty(Node *head)
{
    if(head == NULL){
        return true;
    }else{
        return false;
    }
}


void push_to_queue(Node **head, Node *element)
{
    if((*head) == NULL){
        (*head) = element;
    }else{
        Node *tail = (*head);
		int count = 0;
        while(tail->next != NULL){
            tail = tail->next;
			count++;
			if(count >= 100){
				break;
			}
        }
        tail->next = element;
    }
}

void insert_after(Node *position, Node *entry)
{
    entry->next = position->next;
    position->next = entry;
}

Node *pop_from_queue(Node **head)
{
    Node *popped_node = (*head);
    (*head) = (*head)->next;
    popped_node->next = NULL;
    return popped_node;
    
}
