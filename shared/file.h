#pragma once

#include <sys/cdefs.h>
#include <stddef.h>

#define SUCCESS 0
#define FAILED -1

__BEGIN_DECLS
int file_exists(const char* path);
int mkdirs(const char* dir);
int write_file(const char* file_path, const void* data, const size_t size);
int read_file(const char* file_path, void* data, const size_t size);
__END_DECLS
