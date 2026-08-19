#include "graph_core.h"

void map_header(char *file){
  unsigned char magic[4] = {'C', 'M', 'G', 'P'};

  uint32_t pages = FILESIZE/PAGESIZE;
  
  uint32_t node_pages = (int)(pages * PARTITION_CONST);
  uint32_t bucket_pages = (int)(pages * 2 * PARTITION_CONST);
  uint32_t heap_pages = pages - bucket_pages - node_pages - 1;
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
      nodes[i].edges[e].rel_type = UINT16_MAX;
    }
  }

  nodes[header->max_nodes - 1].data_id = UINT32_MAX;

  EdgeBucket *buckets = (EdgeBucket *)(file + (header->bucket_start_page * PAGESIZE));

  for (i=0;i<header->max_buckets;i++){
    buckets[i].bucket_id = i;
    buckets[i].state = i+1;
    for (int e=0;e<4;e++) {
      buckets[i].edges[e].target_id = 0;
      buckets[i].edges[e].rel_type = UINT16_MAX;
    }
  }

  buckets[header->max_buckets - 1].state = UINT32_MAX;

  uint32_t c;

  SlotS *slots_s = (SlotS *)(file + (header->heap_start_page * PAGESIZE));

  for (i=0;i<header->max_slot_s;i++){
    slots_s[i].slot_id = i;
    slots_s[i].state = i+1;
    memset(slots_s[i].data, '\0', sizeof(slots_s[i].data));
  }
  
  slots_s[i-1].state = UINT32_MAX;

  SlotM *slots_m = (SlotM *)(file + (header->heap_start_page * PAGESIZE + header->max_slot_s * sizeof(SlotS)));

  for (c=0;i<(header->max_slot_s+header->max_slot_m);i++){
    slots_m[c].slot_id = i;
    slots_m[c].state = c+1;
    memset(slots_m[c].data, '\0', sizeof(slots_m[c].data));
    c++;
  }

  slots_m[c-1].state = UINT32_MAX;

  SlotL *slots_l = (SlotL *)(file + (header->heap_start_page * PAGESIZE + header->max_slot_s * sizeof(SlotS) + header->max_slot_m * sizeof(SlotM)));

  for (c=0;i<(header->max_slot_s+header->max_slot_m+header->max_slot_l);i++){
    slots_l[c].slot_id = i;
    slots_l[c].state = c+1;
    memset(slots_l[c].data, '\0', sizeof(slots_l[c].data));
    c++;
  }

  slots_l[c-1].state = UINT32_MAX;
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

uint32_t bucket_alloc(GraphHeader *header, EdgeBucket *buckets){
  uint32_t new_id = header->first_free_bucket_idx;

  if (new_id == UINT32_MAX){
    return UINT32_MAX;
  }

  header->first_free_bucket_idx = buckets[new_id].state;

  buckets[new_id].state = UINT32_MAX - 1;

  header->num_buckets++;

  return new_id;
}

uint32_t bucket_dealloc(GraphHeader *header, EdgeBucket *buckets, uint32_t bucket_id){
  if (bucket_id >= header->max_buckets){
    return UINT32_MAX;
  }

  buckets[bucket_id].state = header->first_free_bucket_idx;
  header->first_free_bucket_idx = bucket_id;

  if (buckets[bucket_id].edges[3].rel_type == UINT16_MAX - 1) {
    bucket_dealloc(header, buckets, buckets[bucket_id].edges[3].target_id);
  }

  for (int e=0;e<4;e++) {
    buckets[bucket_id].edges[e].target_id = 0;
    buckets[bucket_id].edges[e].rel_type = UINT16_MAX;
  }

  header->num_buckets--;

  return 0;
}

uint32_t slot_s_alloc(GraphHeader *header, SlotS *slots_s){
  uint32_t new_id = header->first_free_slot_s_idx;
  
  if(new_id == UINT32_MAX){
    return UINT32_MAX;
  }
  
  header->first_free_slot_s_idx = slots_s[new_id].state;
  slots_s[new_id].state = UINT32_MAX - 1;

  header->num_slot_s++;

  return new_id;
}

uint32_t slot_s_dealloc(GraphHeader *header, SlotS *slots_s, uint32_t slot_id){
  if (slot_id >= header->max_slot_s){
    return UINT32_MAX;
  }

  slots_s[slot_id].state = header->first_free_slot_s_idx;
  header->first_free_slot_s_idx = slot_id;

  memset(slots_s[slot_id].data, '\0', sizeof(slots_s[slot_id].data));

  header->num_slot_s--;

  return 0;
}

uint32_t slot_m_alloc(GraphHeader *header, SlotM *slots_m){
  uint32_t new_id = header->first_free_slot_m_idx;
  
  if(new_id == UINT32_MAX){
    return UINT32_MAX;
  }
  
  header->first_free_slot_m_idx = slots_m[new_id].state;
  slots_m[new_id].state = UINT32_MAX - 1;

  header->num_slot_m++;

  return new_id + header->max_slot_s;
}

uint32_t slot_m_dealloc(GraphHeader *header, SlotM *slots_m, uint32_t slot_id){
  if (slot_id < header->max_slot_s || slot_id >= (header->max_slot_m + header->max_slot_s)){
    return UINT32_MAX;
  }

  slot_id -= header->max_slot_s;

  slots_m[slot_id].state = header->first_free_slot_m_idx;
  header->first_free_slot_m_idx = slot_id;

  memset(slots_m[slot_id].data, '\0', sizeof(slots_m[slot_id].data));

  header->num_slot_m--;

  return 0;
}

uint32_t slot_l_alloc(GraphHeader *header, SlotL *slots_l){
  uint32_t new_id = header->first_free_slot_l_idx;
  
  if(new_id == UINT32_MAX){
    return UINT32_MAX;
  }
  
  header->first_free_slot_l_idx = slots_l[new_id].state;
  slots_l[new_id].state = UINT32_MAX - 1;

  header->num_slot_l++;

  return new_id+header->max_slot_s+header->max_slot_m;
}

uint32_t slot_l_dealloc(GraphHeader *header, SlotL *slots_l, uint32_t slot_id){
  if (slot_id < (header->max_slot_s + header->max_slot_m) || slot_id >= (header->max_slot_l + header->max_slot_m + header->max_slot_s)){
    return UINT32_MAX;
  }

  slot_id -= header->max_slot_m + header->max_slot_s;

  slots_l[slot_id].state = header->first_free_slot_l_idx;
  header->first_free_slot_l_idx = slot_id;

  memset(slots_l[slot_id].data, '\0', sizeof(slots_l[slot_id].data));

  header->num_slot_l--;

  return 0;
}

uint32_t node_alloc(GraphHeader *header, GraphNode *nodes){
  uint32_t new_id = header->first_free_node_idx;
  
  if (new_id == UINT32_MAX){
    return UINT32_MAX;
  }

  header->first_free_node_idx = nodes[new_id].data_id;

  header->num_nodes++;

  nodes[new_id].data_id = UINT32_MAX;
  
  return new_id;
}

uint32_t node_dealloc(char *file, uint32_t node_id){
  uintptr_t engine_pointers[6];
  load_graph(file, engine_pointers);

  GraphHeader *header = (GraphHeader *)engine_pointers[0];
  GraphNode *nodes = (GraphNode *)engine_pointers[1];
  EdgeBucket *buckets = (EdgeBucket *)engine_pointers[2];
  SlotS *slots_s = (SlotS *)engine_pointers[3];
  SlotM *slots_m = (SlotM *)engine_pointers[4];
  SlotL *slots_l = (SlotL *)engine_pointers[5];

  if (node_id >= header->max_nodes){
    return UINT32_MAX;
  }
  
  uint32_t out;

  if (nodes[node_id].data_id >= (header->max_slot_l + header->max_slot_m + header->max_slot_s)){
    // Clearly it wasn't used anyway
  }
  else if (nodes[node_id].data_id >= (header->max_slot_m + header->max_slot_s)){
    out = slot_l_dealloc(header, slots_l, nodes[node_id].data_id);
    if (out == UINT32_MAX){
      return UINT32_MAX-1;
    }
  }
  else if (nodes[node_id].data_id >= header->max_slot_s){
    out = slot_m_dealloc(header, slots_m, nodes[node_id].data_id);
    if (out == UINT32_MAX){
      return UINT32_MAX-1;
    }
  }
  else {
    out = slot_s_dealloc(header, slots_s, nodes[node_id].data_id);
    if (out == UINT32_MAX){
      return UINT32_MAX-1;
    }
  }

  nodes[node_id].data_id = header->first_free_node_idx;
  header->first_free_node_idx = node_id;

  memset(nodes[node_id].flags, 0, sizeof(nodes[node_id].flags));

  if (nodes[node_id].edges[7].rel_type == UINT16_MAX - 1){
    out = bucket_dealloc(header, buckets, nodes[node_id].edges[7].target_id);
    if (out == UINT32_MAX){
      return UINT32_MAX-2;
    }
  }

  for (int e=0;e<8;e++) {
    nodes[node_id].edges[e].target_id = 0;
    nodes[node_id].edges[e].rel_type = UINT16_MAX;
  }

  header->num_nodes--;

  return 0;
}
