#include "graph_ops.h"

int set_node_data(char *file, uint32_t node_id, const char *text){
  uintptr_t engine_pointers[6];
  load_graph(file, engine_pointers);

  GraphHeader *header = (GraphHeader *)engine_pointers[0];
  GraphNode *nodes = (GraphNode *)engine_pointers[1];
  SlotS *slots_s = (SlotS *)engine_pointers[3];
  SlotM *slots_m = (SlotM *)engine_pointers[4];
  SlotL *slots_l = (SlotL *)engine_pointers[5];

  uint32_t slot_id;
  int type;
  size_t len = strnlen(text, MAX_LEN);
  
  if (len == 0){
    printf("Warning: Attempt to assign empty string to data slot, attempt refused\n");
    return 1;
  }
  else if (len >= sizeof(slots_l->data)){
    printf("Error: String size above max capacity\n");
    return 1;
  }
  else if (len >= sizeof(slots_m->data)){
    slot_id = slot_l_alloc(header,slots_l);
    if (slot_id == UINT32_MAX){
      printf("Error: No mode L Slots available, free resources and try again\n");
      return 1;
    }
    slot_id -= (header->max_slot_s + header->max_slot_m);
    strncpy(slots_l[slot_id].data, text, sizeof(slots_l[slot_id].data));
    slot_id += header->max_slot_s + header->max_slot_m;
    type = 2;
  }
  else if (len >= sizeof(slots_s->data)){
    slot_id = slot_m_alloc(header,slots_m);
    if (slot_id == UINT32_MAX){
      printf("Error: No mode M Slots available, free resources and try again\n");
      return 1;
    }
    slot_id -= header->max_slot_s;
    strncpy(slots_m[slot_id].data, text, sizeof(slots_m[slot_id].data));
    slot_id += header->max_slot_s;
    type = 1;
  }
  else {
    slot_id = slot_s_alloc(header,slots_s);
    if (slot_id == UINT32_MAX){
      printf("Error: No mode S Slots available, free resources and try again\n");
      return 1;
    }
    strncpy(slots_s[slot_id].data, text, sizeof(slots_s[slot_id].data));
    type = 0;
  }
  
  if (nodes[node_id].data_id != UINT32_MAX){
    uint32_t out = 0;
    
    if (nodes[node_id].data_id >= (header->max_slot_l + header->max_slot_m + header->max_slot_s)){
      printf("Warning: Node data_id pointing to non-existing slot, overwriting\n");
    }
    else if (nodes[node_id].data_id >= (header->max_slot_m + header->max_slot_s)){
      out = slot_l_dealloc(header, slots_l, nodes[node_id].data_id);
    }
    else if (nodes[node_id].data_id >= header->max_slot_s){
      out = slot_m_dealloc(header, slots_m, nodes[node_id].data_id);
    }
    else {
      out = slot_s_dealloc(header, slots_s, nodes[node_id].data_id);
    }

    if (out == UINT32_MAX){
      switch (type){
        case 2:
          out = slot_l_dealloc(header, slots_l, slot_id);
          break;
        case 1:
          out = slot_m_dealloc(header, slots_m, slot_id);
          break;
        case 0:
          out = slot_s_dealloc(header, slots_s, slot_id);
          break;
        default:
          printf("Internal Error: Type mismatch, something isn't right.");
          return 1;
      }
      if (out == UINT32_MAX){
        printf("Internal Error: How did we get here???");
      }
      return 1;
    }
  }
  nodes[node_id].data_id = slot_id;
  return 0;
}

uintptr_t get_node_data(char *file, uint32_t node_id){
  uintptr_t engine_pointers[6];
  load_graph(file, engine_pointers);

  GraphHeader *header = (GraphHeader *)engine_pointers[0];
  GraphNode *nodes = (GraphNode *)engine_pointers[1];
  SlotS *slots_s = (SlotS *)engine_pointers[3];
  SlotM *slots_m = (SlotM *)engine_pointers[4];
  SlotL *slots_l = (SlotL *)engine_pointers[5];

  uint32_t slot_id = nodes[node_id].data_id;
  
  if (slot_id == UINT32_MAX || slot_id >= (header->max_slot_l + header->max_slot_m + header->max_slot_s)){
    return (uintptr_t)NULL;
  }
  else if (slot_id >= (header->max_slot_m + header->max_slot_s)){
    slot_id -= (header->max_slot_m + header->max_slot_s);
    return (uintptr_t)slots_l[slot_id].data;
  }
  else if (slot_id >= header->max_slot_s){
    slot_id -= header->max_slot_s;
    return (uintptr_t)slots_m[slot_id].data;
  }
  else {
    return (uintptr_t)slots_s[slot_id].data;
  }
}

int traverse_edges(GraphEdge *edges, int limit){
  if (edges[limit-1].rel_type == UINT16_MAX - 1){
    return -2;
  }
  for (int e=0;e<limit;e++){
    if (edges[e].rel_type == UINT16_MAX){
      return e;
    }
  }
  return -1;
}

int add_edge(char *file, uint32_t from_node, uint32_t to_node, uint16_t rel_type){
  uintptr_t engine_pointers[6];
  load_graph(file, engine_pointers);

  GraphHeader *header = (GraphHeader *)engine_pointers[0];
  GraphNode *nodes = (GraphNode *)engine_pointers[1];
  EdgeBucket *buckets = (EdgeBucket *)engine_pointers[2];
  
  if (from_node >= header->max_nodes || to_node >= header->max_nodes){
    printf("Error: Node(s) out of bound\n");
    return 1;
  }

  int edge = traverse_edges(nodes[from_node].edges, 8);

  if (edge >= 0){
    nodes[from_node].edges[edge].target_id = to_node;
    nodes[from_node].edges[edge].rel_type = rel_type;
    return 0;
  }
  else if (edge == -2){
    uint32_t bucket_id = nodes[from_node].edges[7].target_id;
    edge = traverse_edges(buckets[bucket_id].edges, 4);
    while (edge == -2){
      bucket_id = buckets[bucket_id].edges[3].target_id;
      edge = traverse_edges(buckets[bucket_id].edges, 4);
    }
    if (edge >= 0){
      buckets[bucket_id].edges[edge].target_id = to_node;
      buckets[bucket_id].edges[edge].rel_type = rel_type;
      return 0;
    }
    else{
      uint32_t new_id = bucket_alloc(header, buckets);
      if (new_id == UINT32_MAX){
        printf("Error: Couldn't allocate new bucket, free resources and try again\n");
        return 1;
      }
      buckets[new_id].edges[0].target_id = buckets[bucket_id].edges[3].target_id;
      buckets[new_id].edges[0].rel_type = buckets[bucket_id].edges[3].rel_type;
      buckets[bucket_id].edges[3].target_id = new_id;
      buckets[bucket_id].edges[3].rel_type = UINT16_MAX - 1;
    
      buckets[new_id].edges[1].target_id = to_node;
      buckets[new_id].edges[1].rel_type = rel_type;
    }
  }
  else {
    uint32_t new_id = bucket_alloc(header, buckets);
    if (new_id == UINT32_MAX){
      printf("Error: Couldn't allocate new bucket, free resources and try again\n");
      return 1;
    }
    buckets[new_id].edges[0].target_id = nodes[from_node].edges[7].target_id;
    buckets[new_id].edges[0].rel_type = nodes[from_node].edges[7].rel_type;
    nodes[from_node].edges[7].target_id = new_id;
    nodes[from_node].edges[7].rel_type = UINT16_MAX - 1;
    
    buckets[new_id].edges[1].target_id = to_node;
    buckets[new_id].edges[1].rel_type = rel_type;
  }

  return 0;
}

void find_edge(uint32_t *coords, GraphNode *nodes, EdgeBucket *buckets, uint32_t from_node, uint32_t to_node){
  coords[0] = UINT32_MAX;
  coords[1] = UINT32_MAX;
  for (int e=0;e<8;e++){
    if (nodes[from_node].edges[e].target_id == to_node && nodes[from_node].edges[e].rel_type < UINT16_MAX - 1){
      coords[1] = e;
      return;
    }
  }
  if (nodes[from_node].edges[7].rel_type == UINT16_MAX - 1){
    uint32_t bucket_id = nodes[from_node].edges[7].target_id;
    coords[0] = bucket_id;
    int limit = traverse_edges(buckets[bucket_id].edges, 4);
    for (int e=0;e<4;e++){
      if (buckets[bucket_id].edges[e].target_id == to_node && buckets[bucket_id].edges[e].rel_type < UINT16_MAX - 1){
        coords[1] = e;
        return;
      }
    }
    uint32_t next_id;
    while (limit == -2){
      next_id = buckets[bucket_id].edges[3].target_id;
      coords[0] = next_id;
      limit = traverse_edges(buckets[next_id].edges, 4);
      for (int e=0;e<4;e++){
        if (buckets[next_id].edges[e].target_id == to_node && buckets[next_id].edges[e].rel_type < UINT16_MAX - 1){
          coords[1] = e;
          return;
        }
      }
      bucket_id = next_id;
    }
  }
}

void find_last_edge(uint32_t *coords, GraphNode *nodes, EdgeBucket *buckets, uint32_t node_id){
  coords[0] = UINT32_MAX;
  coords[1] = UINT32_MAX;
  coords[2] = UINT32_MAX;
  int edge = traverse_edges(nodes[node_id].edges, 8);
  
  if (edge == -1){
    coords[1] = 7;
    return;
  }
  else if (edge == -2){
    uint32_t bucket_id = nodes[node_id].edges[7].target_id;
    coords[0] = bucket_id;
    int edge = traverse_edges(buckets[bucket_id].edges, 4);
    if (edge == -1){
      coords[1] = 3;
      return;
    }
    else if (edge >= 0){
      coords[1] = edge-1;
      return;
    }
    uint32_t next_id;
    while (edge == -2){
      next_id = buckets[bucket_id].edges[3].target_id;
      coords[2] = bucket_id;
      coords[0] = next_id;
      edge = traverse_edges(buckets[next_id].edges, 4);
      if (edge == -1){
        coords[1] = 3;
        return;
      }
      else if (edge >= 0){
        coords[1] = edge-1;
        return;
      }
      bucket_id = next_id;
    }
  }
  else {
    coords[1] = edge-1;
  }
}


int remove_edge(char *file, uint32_t from_node, uint32_t to_node){
  uintptr_t engine_pointers[6];
  load_graph(file, engine_pointers);

  GraphHeader *header = (GraphHeader *)engine_pointers[0];
  GraphNode *nodes = (GraphNode *)engine_pointers[1];
  EdgeBucket *buckets = (EdgeBucket *)engine_pointers[2];
  
  if (from_node >= header->max_nodes || to_node >= header->max_nodes){
    printf("Error: Node(s) out of bound\n");
    return 1;
  }

  uint32_t target_coords[2];
  uint32_t last_coords[3];

  find_edge(target_coords, nodes, buckets, from_node, to_node);
  find_last_edge(last_coords, nodes, buckets, from_node);

  if (last_coords[1] == UINT32_MAX){
    printf("Error: Node does not have any edges\n");
    return 1;
  }
  else if (target_coords[1] == UINT32_MAX){
    printf("No edge between the nodes has been found\n");
    return 0;
  }
  
  uint32_t t_id = target_coords[0];
  uint32_t l_id = last_coords[0];
  
  if (t_id == UINT32_MAX){
    if (l_id == UINT32_MAX){
      nodes[from_node].edges[target_coords[1]].target_id = nodes[from_node].edges[last_coords[1]].target_id;
      nodes[from_node].edges[target_coords[1]].rel_type = nodes[from_node].edges[last_coords[1]].rel_type;
      nodes[from_node].edges[last_coords[1]].target_id = 0;
      nodes[from_node].edges[last_coords[1]].rel_type = UINT16_MAX;
      return 0;
    }
    nodes[from_node].edges[target_coords[1]].target_id = buckets[l_id].edges[last_coords[1]].target_id;
    nodes[from_node].edges[target_coords[1]].rel_type = buckets[l_id].edges[last_coords[1]].rel_type;
    buckets[l_id].edges[last_coords[1]].target_id = 0;
    buckets[l_id].edges[last_coords[1]].rel_type = UINT16_MAX;
    if (last_coords[1] == 0){
      if (last_coords[2] == UINT32_MAX){
        nodes[from_node].edges[7].target_id = 0;
        nodes[from_node].edges[7].rel_type = UINT16_MAX;
      }
      else {
        buckets[last_coords[2]].edges[3].target_id = 0;
        buckets[last_coords[2]].edges[3].rel_type = UINT16_MAX;
      }
      bucket_dealloc(header, buckets, l_id);
    }
    return 0;
  }
  else{
    buckets[t_id].edges[target_coords[1]].target_id = buckets[l_id].edges[last_coords[1]].target_id;
    buckets[t_id].edges[target_coords[1]].rel_type = buckets[l_id].edges[last_coords[1]].rel_type;
    buckets[l_id].edges[last_coords[1]].target_id = 0;
    buckets[l_id].edges[last_coords[1]].rel_type = UINT16_MAX;
    if (last_coords[1] == 0){
      if (last_coords[2] == UINT32_MAX){
        nodes[from_node].edges[7].target_id = 0;
        nodes[from_node].edges[7].rel_type = UINT16_MAX;
      }
      else {
        buckets[last_coords[2]].edges[3].target_id = 0;
        buckets[last_coords[2]].edges[3].rel_type = UINT16_MAX;
      }
      bucket_dealloc(header, buckets, l_id);
    }
    return 0;
  }
  return 1; // Not supposed to get here anyways
}

uint32_t count_neighbors(char *file, uint32_t node_id){
  uintptr_t engine_pointers[6];
  load_graph(file, engine_pointers);

  GraphNode *nodes = (GraphNode *)engine_pointers[1];
  EdgeBucket *buckets = (EdgeBucket *)engine_pointers[2];

  uint32_t count = 0;
  int edge = traverse_edges(nodes[node_id].edges, 8);

  if (edge >= 0){
    count += edge;
  }
  else if (edge == -1){
    count += 8;
  }
  else {
    count += 7;
    uint32_t bucket_id = nodes[node_id].edges[7].target_id;
    edge = traverse_edges(buckets[bucket_id].edges, 4);
    if (edge >= 0){
      count += edge;
    }
    else if (edge == -1){
      count += 4;
    }
    while (edge == -2){
      count += 3;
      bucket_id = buckets[bucket_id].edges[3].target_id;
      edge = traverse_edges(buckets[bucket_id].edges, 4);
      if (edge >= 0){
        count += edge;
      }
      else if (edge == -1){
        count += 4;
      }
    }
  }
  return count;
}

void get_neighbors(char *file, uint32_t *neighbors, uint32_t node_id){
  uintptr_t engine_pointers[6];
  load_graph(file, engine_pointers);

  GraphHeader *header = (GraphHeader *)engine_pointers[0];
  GraphNode *nodes = (GraphNode *)engine_pointers[1];
  EdgeBucket *buckets = (EdgeBucket *)engine_pointers[2];

  int c = 0;
  for (int e=0;e<8;e++){
    if (nodes[node_id].edges[e].rel_type < UINT16_MAX - 1){
      neighbors[c] = nodes[node_id].edges[e].target_id;
      c++;
    }
  }

  if (nodes[node_id].edges[7].rel_type == UINT16_MAX - 1){
    uint32_t bucket_id = nodes[node_id].edges[7].target_id;
    for (int e=0;e<4;e++){
      if (buckets[bucket_id].edges[e].rel_type < UINT16_MAX - 1){
        neighbors[c] = buckets[bucket_id].edges[e].target_id;
        c++;
      }
    }
    while (buckets[bucket_id].edges[3].rel_type == UINT16_MAX - 1){
      bucket_id = buckets[bucket_id].edges[3].target_id;
      for (int e=0;e<4;e++){
        if (buckets[bucket_id].edges[e].rel_type < UINT16_MAX - 1){
          neighbors[c] = buckets[bucket_id].edges[e].target_id;
          c++;
        }
      }
    }
  }
}

