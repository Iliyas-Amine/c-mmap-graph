#ifndef FILE_MAPPER_H
#define FILE_MAPPER_H

#include "common.h"
#include "graph_core.h"


uintptr_t map_file(const char *filename);
int sync_file(char *file);
int close_file(char *file);

#endif
