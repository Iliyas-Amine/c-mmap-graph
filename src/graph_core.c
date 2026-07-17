#include "graph_core.h"

void map_header(char *file){
  unsigned char magic[4] = {'C', 'M', 'G', 'P'};

  uint32_t pages = FILESIZE/PAGESIZE;
  
  uint32_t node_pages = (int)(pages * PARTITION_CONST);
  uint32_t bucket_pages = (int)(pages * 2 * PARTITION_CONST);
  uint32_t heap_pages = pages - bucket_pages - node_pages;
  uint32_t heap_slot_pages = heap_pages / 3;


  uint32_t node_offset = 1;
  uint32_t bucket_offset = node_offset + node_pages;
  uint32_t heap_offset = bucket_offset + bucket_pages;
  
  uint32_t node_count = node_pages * (PAGESIZE / sizeof(GraphNode));
  uint32_t bucket_count = bucket_pages * (PAGESIZE / sizeof(EdgeBucket));
  uint32_t slot_s_count = (heap_slot_pages + (heap_pages % 3)) * (PAGESIZE / sizeof(SlotS));
  uint32_t slot_m_count = heap_slot_pages * (PAGESIZE / sizeof(SlotM));
  uint32_t slot_l_count = heap_slot_pages * (PAGESIZE / sizeof(SlotL));

  uint32_t root_nodes[MAX_ROOTS];
  int i;
  for (i=0;i<MAX_ROOTS;i++){
    root_nodes[i] = i;
  }

  GraphHeader header = {
  .node_start_page = node_offset,
  .bucket_start_page = bucket_offset,
  .heap_start_page = heap_offset,

  .max_nodes = node_count,
  .num_nodes = 0,
  .max_buckets = bucket_count,
  .num_buckets = 0,
  .max_slot_s = slot_s_count,
  .num_slot_s = 0,
  .max_slot_m = slot_m_count,
  .num_slot_m = 0,
  .max_slot_l = slot_l_count,
  .num_slot_l = 0,

  .first_free_node_idx = 0,
  .first_free_bucket_idx = 0,
  .first_free_slot_s_idx = 0,
  .first_free_slot_m_idx = 0,
  .first_free_slot_l_idx = 0,
  };

  memcpy(header.magic, magic, 4);
  memcpy(header.root_nodes, root_nodes, sizeof(header.root_nodes));
  memset(header.reserved, 0, sizeof(header.reserved));

  memcpy(file, &header, PAGESIZE);
}

void map_scheme(char *file){
  GraphHeader *header = (GraphHeader *) file;

  GraphNode *nodes = (GraphNode *)(file + (header->node_start_page * PAGESIZE));

  uint32_t i;
  for (i=0;i<header->max_nodes;i++){
    nodes[i].node_id = i;
    nodes[i].data_id = i+1;

    memset(nodes[i].flags, 0, sizeof(nodes[i].flags));

    for (int e=0;e<8;e++) {
      nodes[i].edges[e].target_id = 0;
      nodes[i].edges[e].rel_type = 65535;
    }
  }

  nodes[header->max_nodes - 1].data_id = 4294967295;

  EdgeBucket *buckets = (EdgeBucket *)(file + (header->bucket_start_page * PAGESIZE));

  for (i=0;i<header->max_buckets;i++){
    buckets[i].bucket_id = i;
    for (int e=0;e<4;e++) {
      buckets[i].edges[e].target_id = 0;
      buckets[i].edges[e].rel_type = 65535;
    }
    memset(buckets[i].reserved, 0, 4);
  }

  uint32_t c;

  SlotS *slots_s = (SlotS *)(file + (header->heap_start_page * PAGESIZE));

  for (i=0;i<header->max_slot_s;i++){
    slots_s[i].slot_id = i;
    memset(slots_s[i].data, '\0', sizeof(slots_s[i].data));
  }

  SlotM *slots_m = (SlotM *)(file + (header->heap_start_page * PAGESIZE + header->max_slot_s * sizeof(SlotS)));

  for (c=0;i<(header->max_slot_s+header->max_slot_m);i++){
    slots_m[c].slot_id = i;
    memset(slots_m[c].data, '\0', sizeof(slots_m[c].data));
    c++;
  }

  SlotL *slots_l = (SlotL *)(file + (header->heap_start_page * PAGESIZE + header->max_slot_s * sizeof(SlotS) + header->max_slot_m * sizeof(SlotM)));

  for (c=0;i<(header->max_slot_s+header->max_slot_m+header->max_slot_l);i++){
    slots_l[c].slot_id = i;
    memset(slots_l[c].data, '\0', sizeof(slots_l[c].data));
    c++;
  }
}

void load_graph(char *file, uintptr_t *out_pointers){
  GraphHeader *header = (GraphHeader *)file;
  GraphNode *nodes = (GraphNode *)(file + (header->node_start_page * PAGESIZE));
  EdgeBucket *buckets = (EdgeBucket *)(file + (header->bucket_start_page * PAGESIZE));
  SlotS *slots_s = (SlotS *)(file + (header->heap_start_page * PAGESIZE));
  SlotM *slots_m = (SlotM *)(file + (header->heap_start_page * PAGESIZE + header->max_slot_s * sizeof(SlotS)));
  SlotL *slots_l = (SlotL *)(file + (header->heap_start_page * PAGESIZE + header->max_slot_s * sizeof(SlotS) + header->max_slot_m * sizeof(SlotM)));


  out_pointers[0] = (uintptr_t)header;
  out_pointers[1] = (uintptr_t)nodes;
  out_pointers[2] = (uintptr_t)buckets;
  out_pointers[3] = (uintptr_t)slots_s;
  out_pointers[4] = (uintptr_t)slots_m;
  out_pointers[5] = (uintptr_t)slots_l;
}
