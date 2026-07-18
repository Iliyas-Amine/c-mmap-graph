#ifndef FILE_MAPPER_H
#define FILE_MAPPER_H

#include "globals.h"
#include "graph_core.h"
#include <sys/stat.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <stdint.h>
#include <stdio.h>
#include <unistd.h>

uintptr_t map_file(const char *filename);
int sync_file(char *file);
int close_file(char *file);

#endif
