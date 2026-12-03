#pragma once
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <ctype.h>
#include "../include/bpb.h"
#include "../include/snde.h"

// upper 4 bits of FAT entry are reserved and need to be masked out
#define hi4BitMask 0xF0000000
#define FAT_EOF 0xFFFFFFF
#define SP 0x20 // Space
static const char DOT[DIR_MAX_NAME_SZ] = {".          "};
static const char DOTDOT[DIR_MAX_NAME_SZ] = {"..         "};

extern char* fname;
extern unsigned int currentCluster;

// Iterates through clusters in a file/directory starting from fp
#define forClusInFile(fp) for(; ftellCluster(fp) < MaxValidClusInclRes; fpToNextClus(fp))

/* Opens the file (with mode r+) at pos and returns the FILE*. */
FILE* fopenAt(long pos);

/* Gets the byte position of the fatEntNum fat entry */
unsigned int fatEntPos(unsigned int fatEntNum);

/* Gets the byte position of the data cluster corresponding to the fatEntNum. */
unsigned int dataClusPos(unsigned int fatEntNum);

/* Gets the next cluster number from the FAT.
 * Clusters 0~1 are the reserved clusters. */
unsigned int nextCluster(unsigned int cluster);

/* Returns 0 when the SNDE is not empty. */
int dirEntIsEmpty(SNDE entry);

// Grab the cluster from the file positon
unsigned int ftellCluster(FILE* fp);

/* Moves the file pos to the next cluster.
 *
 * Assumes the entire cluster has been read, and the file position is on cluster + 1.
 * Does not use SEEK_CUR because internally, fseek only uses SEEK_SET or SEEK_END.
 */
FILE* fpToNextClus(FILE* fp);

/* Returns a FILE* to the first empty directory entry in a given cluster.
 * Returns NULL if there are no empty entries.
 */
FILE* getEmptyDirEnt(unsigned int cluster);

/* Returns the cluster number of the first free cluster,
 * returns 0 if an empty cluster was not found.
 */
unsigned int findFreeClus();

/* Allocates a cluster, returns the clusterNum (or 0 if allocation failed).
 *
 * The FAT entry is set to FAT_EOF
 */
unsigned int allocateCluster();

/* Sets the given cluster's FAT entry to 0.
 * Does not do anything about potential orphans.
 */
void freeCluster(unsigned int cluster);

/* Grows a file/directory at a given cluster
 * - returns 0 when allocation fails
 */
unsigned int fgrow(unsigned int cluster);

/* Constructs an SNDE.
 * cluster:
 * - the cluster allocated to the entry
 * mode:
 * - 'd' for directory
 * - 'f' for file
 */
SNDE mkDirEnt(const char* dirname, unsigned int cluster, char mode);

/* Returns 0 if the given name does not exist in the directory
 * Excludes longName entries from the search
 */
int nameExistsInDir(char name[DIR_MAX_NAME_SZ], unsigned int dirCluster);

/* Converts user provided dir name into a fat32 legal name.
 * Prints errors when illegal names given, and returns NULL.
 *
 * Also checks current cluster for name collisions
 *
 * FREE THE STRING WHEN DONE
 */
char* legalizeDirName(char* dirname);

/* Backend of mkdir() and creat()
 * Returns the allocated cluster (or 0 if there was an error)
 */
unsigned int _mkFileOrDir(char* dirname, char mode);

/* Create a directory in the currentDirectory */
void mkdir(char* dirname);

/* Create a file in the currentDirectory */
void creat(char* fname);
