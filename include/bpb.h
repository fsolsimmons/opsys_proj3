#pragma once
/* BPB fields
 * any field with a pre-ceeding dunder will be in big endian
 * */
typedef struct __attribute__((packed)) {
  unsigned char __BS_jmpBoot[3];
  unsigned long BS_OEMName;
  unsigned short BPB_BytsPerSec;
  unsigned char BPB_SecPerClus;
  unsigned short BPB_RsvdSecCnt;
  unsigned char BPB_NumFATs;
  unsigned short BPB_RootEntCnt;
  unsigned short BPB_TotSec16;
  unsigned char BPB_Media;
  unsigned short BPB_FATSz16;
  unsigned short BPB_SecPerTrk;
  unsigned short BPB_NumHeads;
  unsigned int BPB_HiddSec;
  unsigned int BPB_TotSec32;
  // extended FAT32
  unsigned int BPB_FATSz32;
  unsigned short BPB_ExtFlags;
  unsigned short BPB_FSVer;
  unsigned int BPB_RootClus;
  unsigned short BPB_FSInfo;
  unsigned short BPB_BkBootSec;
  unsigned char __BPB_Reserved[12];
  unsigned char BS_DrvNum;
  unsigned char BS_Reserved1;
  unsigned char BS_BootSig;
  unsigned int BS_VolID;
  unsigned char __BS_VolLab[11];
  unsigned long BS_FilSysType;
  unsigned char __[420];
  unsigned short Signature_word;
} BPB;
extern BPB bpb; // global variable from main.c

/* A bunch of handles and formulas as macros for BPB calculations */

// Minimum clusters in a FAT32 volume ~ fat32 spec (3.5)
#define MinFAT32DataClus 65525

#define Fat32BytesPerEntry 4
#define SecToBytes(sec) ((sec) * bpb.BPB_BytsPerSec)
#define BytesPerClus (bpb.BPB_BytsPerSec * bpb.BPB_SecPerClus)

// Count of sectors occupied by the root directory: RootDirSectors ~ fat32 spec (3.4)
#define RootDirSectors (((bpb.BPB_RootEntCnt * 32) + (bpb.BPB_BytsPerSec - 1))\
        / bpb.BPB_BytsPerSec)

// Sectors occupied by one FAT: Fatsz ~ fat32 spec (3.5)
#define FATSz (bpb.BPB_FATSz16 != 0 ? bpb.BPB_FATSz16 : bpb.BPB_FATSz32)

// Total Sectors on the volume: TotSec ~ fat32 spec (3.5)
#define TotSec (bpb.BPB_TotSec16 != 0 ? bpb.BPB_TotSec16 : bpb.BPB_TotSec32)

#define ReservedSectors (bpb.BPB_RsvdSecCnt)

// First sector of the FAT segment
#define FirstFatSec (ReservedSectors)

// Total sectors occupied by the FATs
#define FATSectors (bpb.BPB_NumFATs * FATSz)

// First sector of the data segment
#define FirstDataSec (ReservedSectors + FATSectors + RootDirSectors)

// Number of sectors in the data segment: DataSec ~ fat32 spec (3.5)
#define DataSectors (TotSec - ReservedSectors + FATSectors + RootDirSectors)

// Number of data clusers: CountOfClusters ~ fat32 spec (3.5)
#define DataClusters (DataSectors / bpb.BPB_SecPerClus)

// This is technically wrong according to fat32 spec 4.4
// Being used since MaxValidClusterNum is greater than this number in the
// provided img
#define EntriesPerFat (SecToBytes(FATSz) / Fat32BytesPerEntry)

// Maximum Valid Cluster Number: MAX ~ fat32 spec 3.5
// added 1 to have it not be zero indexed, so comparisons in loop are < instead of <=
// and dont need to +1 when malloc
#define MaxValidClus (((DataClusters + 2) <= EntriesPerFat)\
                                                  ? DataClusters + 2 : EntriesPerFat)

// Maximum Valid Cluster Number including the two reserved clusters ~ fat32 spec 3.5
// The spec says +1, but... typo methinks
#define MaxValidClusInclRes (MaxValidClus + 2)
