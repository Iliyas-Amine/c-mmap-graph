#include "api/api.h"
#include "file_mapper.h"
#include "graph_core.h"
#include "graph_ops.h"


OpenResult openGraph(const char *filename){
  uintptr_t fileptr = map_file(filename);
  OpenResult res;
  res.handle = NULL;
  switch (fileptr){
    case UINTPTR_MAX:
      res.status = EMMAP;
      break;
    case UINTPTR_MAX-1:
      res.status = ECREAT;
      break;
    case UINTPTR_MAX-2:
      res.status = EOPEN;
      break;
    default:
      res.status = OK;
      res.handle = (void*)fileptr;
  }
  return res;
}


Result syncGraph(void* handle){
  if (!handle) return EIARG;
  int code = sync_file((char*)handle);
  if (code != 0) return ESYNC;
  return OK;
}


Result closeGraph(void* handle){
  if (!handle) return EIARG;
  int code = close_file((char*)handle);
  if (code != 0) return ESYNC;
  return OK;

}


NCreateResult createNode(void* handle){
  NCreateResult res;
  res.node_id = UINT32_MAX;

  if (!handle){
    res.status = EIARG;
    return res;
  }
  
  uintptr_t engine_pointers[6];
  load_graph((char*)handle, engine_pointers);

  GraphHeader *header = (GraphHeader *)engine_pointers[0];
  GraphNode *nodes = (GraphNode *)engine_pointers[1];
  
  uint32_t node_id = node_alloc(header, nodes);
  if (node_id == UINT32_MAX){
    res.status = ENNODE;
    return res;
  }

  res.status = OK;
  res.node_id = node_id;
  return res;
}


Result killNode(void* handle, uint32_t node_id){
  if (!handle) return EIARG;
  uint32_t code = node_dealloc((char*)handle, node_id);
  switch (code){
    case UINT32_MAX:
      return EBNODE;
    case UINT32_MAX-1:
      return EIDSLT;
    case UINT32_MAX-2:
      return EBBUCK;
    default:
      return OK;
  }
}


NGetResult getNodeData(void* handle, uint32_t node_id){
  NGetResult res;
  res.content = NULL;
  if (!handle){
    res.status = EIARG;
    return res;
  }

  uintptr_t data = get_node_data((char*)handle, node_id);
  if (data == UINTPTR_MAX){
    res.status = EBNODE;
    return res;
  }
  else if (data == 0){
    res.status = EIDSLT;
    return res;
  }
  
  res.content = (char*)data;
  res.status = OK;
  return res;
}


Result setNodeData(void* handle, uint32_t node_id, char* content){
  if (!handle) return EIARG;

  int code = set_node_data((char*)handle, node_id, content);
  switch (code){
    case 1:
      return EBNODE;
    case 2:
      return ELNSTR;
    case 3:
      return ENLSLT;
    case 4:
      return ENMSLT;
    case 5:
      return ENSSLT;
    case 6:
      return ERR;
    default:
      return OK;
  }
}


Result addEdge(void* handle, uint32_t from_node, uint32_t to_node, uint16_t rel_type){
  if (!handle) return EIARG;
  int code = add_edge((char*)handle, from_node, to_node, rel_type);
  switch (code){
    case 1:
      return EBNODE;
    case 2:
      return EBBUCK;
    default:
      return OK;
  }
}


Result removeEdge(void* handle, uint32_t from_node, uint32_t to_node){
  if (!handle) return EIARG;
  int code = remove_edge((char*)handle, from_node, to_node);
  switch (code){
    case 1:
      return EBNODE;
    case 2:
      return ERR; 
    default:
      return OK;
  }
}


ECheckResult checkEdge(void* handle, uint32_t from_node, uint32_t to_node){
  ECheckResult res;
  res.exists = false;
  if (!handle){
    res.status = EIARG;
    return res;
  }

  uint32_t coords[2];
  uintptr_t engine_pointers[6];
  load_graph((char*)handle, engine_pointers);

  GraphNode *nodes = (GraphNode *)engine_pointers[1];
  EdgeBucket *buckets = (EdgeBucket *)engine_pointers[2];

  find_edge(coords, nodes, buckets, from_node, to_node);

  res.exists = coords[1] == UINT32_MAX;
  res.status = OK;
  return res;
}


NeighborCountResult countNeighbors(void* handle, uint32_t node_id){
  NeighborCountResult res;
  res.count = -1;
  if (!handle) {
    res.status = EIARG;
    return res;
  }
  
  res.count = count_neighbors((char*)handle, node_id);
  res.status = OK;
  return res;
}


Result getNeighbors(void* handle, uint32_t node_id, uint32_t *neighbors){
  if (!handle) {
    return EIARG;
  }

  get_neighbors((char*)handle, neighbors, node_id);
  return OK;
}
