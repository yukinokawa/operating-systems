#ifndef __COMMON_H__
#define __COMMON_H__

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "types.h"

extern Node *node_pool_head;
extern Node *job_queue_head;
extern Node *ready_queue_head;

void init(char *input_file_name);

Json *parse_json(char *input_file_name, int *total_num_of_jobs);

void create_node_pool(int max_job_num);

Node *get_node_from_pool();

void return_node_to_pool(Node *returned_node);

void free_node_pool();

void create_job_queue(Json *parsed_json, int total_num_of_jobs);

bool queue_is_empty(Node *head);

void push_to_queue(Node **head, Node *element);

void insert_after(Node *position, Node *entry);

Node *pop_from_queue(Node **head);

#endif
