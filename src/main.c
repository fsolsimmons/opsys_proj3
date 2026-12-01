#include "../include/execute.h"
#include "../include/fat32.h"
#include "../include/lexer.h"
#include <stdio.h>

#define EXIT -1
#define RW "r+"

// Name of the ISO
char *fname;
// currnet path inside the ISO
char *path;
// BIOS parameter block, note that any char* are in big endian
BPB bpb;

unsigned int currentCluster;

// Parses the bpb using fread, which makes any non char*
// into little endian
void parse_BPB() {
  FILE *fp = fopen(fname, RW);
  fread(&bpb, sizeof(BPB), 1, fp);
  fclose(fp);
}

// Parses the BPB and prints various fields
void info() {
  parse_BPB();
  printf("Bytes Per Sector: %i\n", bpb.BPB_BytsPerSec);
  printf("Sectors Per Cluster: %i\n", bpb.BPB_SecPerClus);
  printf("Total clusters in Data Region: %i\n", DataClusters);
  printf("# of entries in one FAT: %i\n", EntriesPerFat);
  printf("Size of Image (bytes): %i\n", SecToBytes(bpb.BPB_TotSec32));
  printf("Root Cluster: %i\n\n", bpb.BPB_RootClus);
}

// lists files and directories in the current directory
void list_directory() {
  FILE *fp = fopen(fname, RW);

  unsigned int count;

  SNDE *entries = get_directory_entries(fp, currentCluster, &count);

  // printf("Current cluster: %u\n", currentCluster);
  // printf("Entry Count: %u\n", count);

  if (entries) {
    if (currentCluster != bpb.BPB_RootClus)
      printf("../\n");

    printf("./\n");

    for (unsigned int i = 0; i < count; ++i) {
      printf("%.11s\n", entries[i].DIR_Name);
    }

    free(entries);
  } else {
    printf("Issue loading Directory");
  }

  fclose(fp);
}

// change current directory
void change_directory(char *new_directory) {}

// "Mounts" the image (initializes data)
bool mount() {
  FILE *fp = fopen(fname, RW);
  path = "";

  if (fp == NULL) {
    printf("Error: %s does not exist", fname);
    return false;
  }

  parse_BPB();

  if (DataClusters < MinFAT32DataClus) {
    printf("Error: %s is not a FAT32 image", fname);
    fclose(fp);
    return false;
  }

  currentCluster = bpb.BPB_RootClus;

  fclose(fp);
  return true;
}

// Unmounts the image (destructs data)
// Close any open file pointers here
void umount() {}

// Displays the user prompt and handles the input
int prompt() {
  printf("%s/%s>", fname, path);
  tokenlist *tokens = get_command();
  printf("\n");
  int result = run_command(tokens);
  free_tokens(tokens);
  return result;
}

int main(int argc, char **argv) {
  if (argc != 2) {
    printf("Error: No FAT32 File provided, expected: ./filesys [FAT32 ISO]");
    return -1;
  }
  fname = argv[1];

  if (!mount()) {
    return -1;
  }
  info();
  // TEST printing more data...
  printf("firstFATSec(bytes): %d\n", SecToBytes(FirstFatSec));
  printf("firstDataSec(bytes): %d\n", SecToBytes(FirstDataSec));
  printf("sizeofSNDE: %lu\n", sizeof(SNDE));
  // TEST looking at root cluster entries...
  FILE *fp = fopen(fname, RW);
  fseek(fp, SecToBytes(FirstDataSec) + 32 * 3, SEEK_SET);
  SNDE ent;
  fread(&ent, sizeof(SNDE), 1, fp);
  fclose(fp);
  printf("Entry name: %s\n", ent.DIR_Name);
  printf("IsLongName?: %s\n\n",
         (ent.DIR_Attr & ATTR_LONG_NAME) ? "true" : "false");

  while (prompt() != EXIT) {
  }

  umount();
  return 0;
}
