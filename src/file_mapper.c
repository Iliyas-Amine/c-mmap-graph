#include "file_mapper.h"

int _file_exist(const char *filename){
  struct stat sb;
  if (stat(filename, &sb) == -1 && errno == ENOENT){
    return 0;
  }
  return 1;
}

int _create_file(const char *filename, int *fd){
  *fd = open(filename, O_RDWR | O_CREAT | O_EXCL, S_IRUSR | S_IWUSR);
  if (*fd == -1){
    perror("Error creating the file");
    return -1;
  }

  int ret = lseek(*fd, FILESIZE-1, SEEK_SET);
  if (ret == -1){
    close(*fd);
    perror("Error calling 'lseek()' to stretch the file");
    return -1;
  }

  ret = write(*fd, "", 1);
  if (ret == -1){
    close(*fd);
    perror("Error writing a byte at the end of the file");
    return -1;
  }

  return 0;
}

int _open_file(const char *filename, int *fd){
  *fd = open(filename, O_RDWR);
  if (*fd == -1){
    perror("Error opening the file");
    return -1;
  }

  struct stat sb;
  if (fstat(*fd, &sb) == -1){
    close(*fd);
    perror("Error reading the file stat");
    return -1;
  }
  
  if (sb.st_size != FILESIZE){
    printf("Error: size of file is %ld not %d\n", sb.st_size, FILESIZE);
    close(*fd);
    return -1;
  }
  return 0;
}

uintptr_t map_file(const char *filename){
  int fd;
  int out;
  int build = 0;

  if (_file_exist(filename)){
    out = _open_file(filename, &fd);
    if (out == -1){
      return UINTPTR_MAX;
    }
  }
  else{
    out = _create_file(filename, &fd);
    if (out == -1){
      return UINTPTR_MAX;
    }
    build = 1;
  }
  
  char *file = mmap(NULL, FILESIZE, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
  close(fd);

  if (build){
    map_header(file);
    map_scheme(file);
  }

  return (uintptr_t)file;
}

int sync_file(char *file){
  int code = msync(file, FILESIZE, MS_ASYNC);
  if (code == -1){
    perror("Error syncing the file");
    return 1;
  }
  return 0;
}

int close_file(char *file){
  int code = munmap(file, FILESIZE);
  if (code == -1){
    perror("Error closing the file");
    return 1;
  }
  return 0;
}


