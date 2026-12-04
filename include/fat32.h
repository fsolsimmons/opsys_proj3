// helper functions for FAT32 nonsense
#pragma once
#include "bpb.h"
#include "snde.h"
#include <ctype.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern BPB bpb;
#define FstClus(snde)                                                          \
  ((unsigned int)snde.DIR_FstClusHI << 16) | snde.DIR_FstClusLO
#define RW "r+"
extern unsigned int currentCluster;
extern char *fname;

/* Opens the file (with mode r+) at pos and returns the FILE*. */
FILE *fopenAt(long pos);

/* Gets the byte position of the fatEntNum fat entry */
unsigned int fatEntPos(unsigned int fatEntNum);

/* Gets the next cluster number from the FAT.
 * Clusters 0~1 are the reserved clusters. */
unsigned int nextCluster(unsigned int cluster);

void uppercase(char *str);

bool find_entry(FILE *fp, char *filename, bool dir, SNDE *result,
                unsigned int *result_offset);

bool is_valid_entry(SNDE entry);

// FILENAMEEXT -> FILENAME.EXT
bool fix_short_name(char *input, char output[13]);

// returns an array of short name directory entries at the given cluster where
// count is array length
SNDE *get_cluster_entries(FILE *fp, unsigned int cluster, unsigned int *count);

// PLEASE FREE THE TABLE WHEN YOU ARE DONE
// TODO: expand this to read multiple cluster long FATs
uint32_t *fat(FILE *fp, unsigned int sector);

// returns an array of size "capacity" of short name directory entries at the
// directory that begins at cluster "start"
SNDE *get_directory_entries(FILE *fp, unsigned int start,
                            unsigned int *capacity);

// finds a directory of a given name in a directory starting at the given
// cluster
unsigned int find_directory(FILE *fp, unsigned int cluster,
                            unsigned char *name);
