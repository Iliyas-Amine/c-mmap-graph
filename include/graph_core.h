#ifndef GRAPH_CORE_H
#define GRAPH_CORE_H

#include "globals.h"
#include <stdint.h>
#include <string.h>

typedef struct {
  uint32_t target_id; // 4 bytes; Either node id or edge bucket id
  uint16_t rel_type; // 2 bytes; 65534 reserved for bucket overflow rel; 65535 reserved for inactive edge
}__attribute__((packed)) GraphEdge;

typedef struct {
  uint32_t node_id; // 4 bytes
  uint32_t data_id; // 4 bytes
  GraphEdge edges[8]; // 48 bytes
  uint16_t flags[4]; // 8 bytes
}__attribute__((packed)) GraphNode;

typedef struct {
  uint32_t bucket_id; // 4 bytes
  GraphEdge edges[4]; // 24 bytes
  uint8_t reserved[4]; // 4 bytes
}__attribute__((packed)) EdgeBucket;

typedef struct {
  uint32_t slot_id; // 4 bytes
  char data[252]; // 252 bytes
}__attribute__((packed)) SlotS;

typedef struct {
  uint32_t slot_id; // 4 bytes
  char data[508]; // 508 bytes
}__attribute__((packed)) SlotM;

typedef struct {
  uint32_t slot_id; // 4 bytes
  char data[1020]; // 1020 bytes
}__attribute__((packed)) SlotL;

typedef struct {
  unsigned char magic[4];     // 4 bytes
  
  uint32_t node_start_page;   // 4 bytes
  uint32_t bucket_start_page; // 4 bytes
  uint32_t heap_start_page;   // 4 bytes

  uint32_t max_nodes;  // 4 bytes
  uint32_t num_nodes;  // 4 bytes
  uint32_t max_buckets;  // 4 bytes
  uint32_t num_buckets;  // 4 bytes
  uint32_t max_slot_s; // 4 bytes
  uint32_t num_slot_s; // 4 bytes
  uint32_t max_slot_m; // 4 bytes
  uint32_t num_slot_m; // 4 bytes
  uint32_t max_slot_l; // 4 bytes
  uint32_t num_slot_l; // 4 bytes

  uint32_t first_free_node_idx;   // 4 bytes
  uint32_t first_free_bucket_idx; // 4 bytes
  uint32_t first_free_slot_s_idx; // 4 bytes
  uint32_t first_free_slot_m_idx; // 4 bytes
  uint32_t first_free_slot_l_idx; // 4 bytes
  
  uint32_t root_nodes[256]; // 1024 bytes

  uint8_t reserved[2996]; // Padding the rest of the page
} GraphHeader;

void map_header(char *file);
void map_scheme(char *file);
void load_graph(char *file, uintptr_t *out_pointers);


#endif
