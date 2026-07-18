#ifndef GRAPH_OPS_H
#define GRAPH_OPS_H

#include "globals.h"
#include "graph_core.h"
#include <stdio.h>

int set_node_data(char *file, uint32_t node_id, const char *text);
uintptr_t get_node_data(char *file, uint32_t node_id);
int traverse_edges(GraphEdge *edges, int limit);
int add_edge(char *file, uint32_t from_node, uint32_t to_node, uint16_t rel_type);
void find_edge(uint32_t *coords, GraphNode *nodes, EdgeBucket *buckets, uint32_t from_node, uint32_t to_node);
void find_last_edge(uint32_t *coords, GraphNode *nodes, EdgeBucket *buckets, uint32_t node_id);
int remove_edge(char *file, uint32_t from_node, uint32_t to_node);
uint32_t count_neighbors(char *file, uint32_t node_id);
void get_neighbors(char *file, uint32_t *neighbors, uint32_t node_id);

#endif
