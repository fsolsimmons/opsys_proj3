#pragma once
#include "fat32.h"

#define r 0
#define w 1
#define rw 2

extern char *path;
extern char *fname;

void mv(char *src, char *dst);

void write(char *src, char *data);
