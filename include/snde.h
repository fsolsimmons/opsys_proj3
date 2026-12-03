/* Short Name Directory Entry */
#pragma once
#include "bpb.h"

#define DIR_MAX_NAME_SZ 11
#define DIR_MAIN_NAME_SZ 8
#define SNDE_PER_CLUS (BytesPerClus/sizeof(SNDE))

typedef struct __attribute__((packed)) {
    unsigned char DIR_Name[DIR_MAX_NAME_SZ];
    // File attributes (defined as macros in sdne.h):
    //  ATTR_READ_ONLY 0x01,
    //  ATTR_HIDDEN    0x02,
    //  ATTR_SYSTEM    0x04,
    //  ATTR_VOLUME_ID 0x08,
    //  ATTR_DIRECTORY 0x10,
    //  ATTR_ARCHIVE   0x20,
    //  ATTR_LONG_NAME (ATTR_READ_ONLY | ATTR_HIDDEN | ATTR_SYSTEM | ATTR_VOLUME_ID).
    unsigned char DIR_Attr;
    // Reserved. Must be set to 0.
    unsigned char DIR_NTRes;
    // Component of file creation time, count of tenths of a second.
    // Valid range is 0~199 inclusive.
    unsigned char DIR_CrtTimeTenth;
    // Creation time. Granularity is 2 seconds.
    unsigned short DIR_CrtTime;
    // Creation date.
    unsigned short DIR_CrtDate;
    //Last access date, updated on a write operation.
    unsigned short DIR_LstAccDate;
    // High word of first data cluster number for file/directory
    // described by this entry.
    unsigned short DIR_FstClusHI;
    unsigned short DIR_WrtTime;
    unsigned short DIR_WrtDate;
    // Low word of first data cluster number for file/directory
    // described by this entry.
    unsigned short DIR_FstClusLO;
    // File/dir size in bytes
    unsigned int DIR_FileSize;
} SNDE;

#define ATTR_READ_ONLY 0x01
#define ATTR_HIDDEN    0x02
#define ATTR_SYSTEM    0x04
#define ATTR_VOLUME_ID 0x08
#define ATTR_DIRECTORY 0x10
#define ATTR_ARCHIVE   0x20
#define ATTR_LONG_NAME (ATTR_READ_ONLY | ATTR_HIDDEN | ATTR_SYSTEM | ATTR_VOLUME_ID)
