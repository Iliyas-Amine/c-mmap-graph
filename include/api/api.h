#ifndef API_H
#define API_H

#define API __attribute__((visibility("default")))

#include <stdbool.h>
#include <stdint.h>

typedef enum {
  // General Results
  OK          = 0, // Proper Execution
  EIARG       = 1, // Error with Invalid Argument(s)
  ERR         = 2, // Error with Internal or Improbable Cause
  ELNSTR      = 3, // Error from inadequate String Length

  //IO Related
  ECREAT      = 4, // Error during file Creation
  EOPEN       = 5, // Error during file Opening
  EMMAP       = 6, // Error during file mapping from MMAP
  ESYNC       = 7, // Error during file syncing from MSYNC
  ECLOSE      = 8, // Error during file closing from MUNMAP

  // Availability Related
  ENSSLT      = 9, // Error No free S-Slots
  ENMSLT     = 10, // Error No free M-Slots
  ENLSLT     = 11, // Error No free L-Slots
  ENNODE     = 12, // Error No free Nodes
  ENBUCK     = 13, // Error No free Buckets

  // ID Related
  EIDSLT     = 14, // Error Incorrect Slot ID
  EBNODE     = 15, // Error Node ID out of Bound
  EBBUCK     = 16, // Error Bucket ID out of Bound
} Result;

// Wrapped Return Structs
typedef struct {
  Result status;
  void* handle;
} OpenResult;

typedef struct {
  Result status;
  uint32_t node_id;
} NCreateResult;

typedef struct {
  Result status;
  const char *content;
} NGetResult;

typedef struct {
  Result status;
  bool exists;
} ECheckResult;

typedef struct {
  Result status;
  uint32_t count;
} NeighborCountResult;

// IO Functions
API OpenResult openGraph(const char *filename); // Done
API Result     syncGraph(void* handle);         // Done 
API Result     closeGraph(void* handle);        // Done

// Node Functions
API NCreateResult createNode(void* handle);                                   // Done
API Result        killNode(void* handle, uint32_t node_id);                   // Done 
API NGetResult    getNodeData(void* handle, uint32_t node_id);                // Done 
API Result        setNodeData(void* handle, uint32_t node_id, char* content); // Done

// Edge Functions
API Result addEdge(void* handle, uint32_t from_node, uint32_t to_node, uint16_t rel_type);  // Done
API Result removeEdge(void* handle, uint32_t from_node, uint32_t to_node);                  // Done
API ECheckResult   checkEdge(void* handle, uint32_t from_node, uint32_t to_node);           // Done

// Neighbor Functions
API NeighborCountResult countNeighbors(void* handle, uint32_t node_id);       // Done
API Result getNeighbors(void* handle, uint32_t node_id, uint32_t *neighbors); // Done

#endif
