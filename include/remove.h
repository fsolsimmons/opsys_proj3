#pragma once
#include "fat32.h"

extern BPB bpb;
extern unsigned int currentCluster;
extern char *fname;

void remove_orphan(FILE *fp, SNDE orphan, unsigned int orphan_offset);

void rm(char *filename);

void removedir(char *dirname);
