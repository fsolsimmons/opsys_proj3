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

/* A bunch of formulas as macros for BPB calculations
 * Requires using "extern bpb" if not calling from main
 * */
// Minimum clusters in a FAT32 volume
#define MinFAT32DataClus 65525
#define Fat32BytesPerEntry 4
// Count of sectors occupied by the root directory
#define RootDirSectors                                                         \
  ((bpb.BPB_RootEntCnt * 32 + bpb.BPB_BytsPerSec - 1) / bpb.BPB_BytsPerSec)
#define FATSz (bpb.BPB_FATSz16 != 0 ? bpb.BPB_FATSz16 : bpb.BPB_FATSz32)
#define TotSec (bpb.BPB_TotSec16 != 0 ? bpb.BPB_TotSec16 : bpb.BPB_TotSec32)
#define ReservedSectors (bpb.BPB_RsvdSecCnt)
#define FirstFatSec (ReservedSectors)
#define FATSectors (bpb.BPB_NumFATs * FATSz)
#define FirstDataSec (ReservedSectors + FATSectors + RootDirSectors)
#define DataSectors (TotSec - ReservedSectors + FATSectors + RootDirSectors)
#define DataClusters (DataSectors / bpb.BPB_SecPerClus)
#define SecToBytes(sec) ((sec) * bpb.BPB_BytsPerSec)
#define EntriesPerFat SecToBytes(FATSz) / Fat32BytesPerEntry
#define BytesPerClus bpb.BPB_BytsPerSec *bpb.BPB_SecPerClus
