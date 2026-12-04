#pragma once
#include "fat32.h"

extern char *path;

void list_directory();

void change_directory(char *new_directory);
