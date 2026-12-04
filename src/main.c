#include "../include/execute.h"
#include "../include/fat32.h"
#include "../include/lexer.h"
#include <stdio.h>
#include <string.h>

#include "read.h"

#define EXIT -1
#define NOTFOUND 0
#define RW "r+"

// Name of the ISO
char *fname;
// current path inside the ISO
char *path;
// BIOS parameter block, note that any char* are in big endian
BPB bpb;
//Open File Table
OPEN_FILE open_file_table[10];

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
  // TEST
  // printf("firstFATSec(bytes): %d\n", SecToBytes(FirstFatSec));
  // printf("firstDataSec(bytes): %d\n", SecToBytes(FirstDataSec));
  // extern unsigned int dataClusPos(unsigned int);
  // extern unsigned int fatEntPos(unsigned int);
  // printf("\n\nCurrent cluster: %d\n", currentCluster);
  // printf("Current clus datapos: %d\n", dataClusPos(currentCluster));
  // printf("Current clus fatpos: %d\n", fatEntPos(currentCluster));
}

// "Mounts" the image (initializes data)
bool mount() {
  FILE *fp = fopen(fname, RW);
  path = malloc(sizeof(char));
  path[0] = '\0';

  if (fp == NULL) {
    printf("Error: %s does not exist", fname);
    return false;
  }

  parse_BPB();

  // Check FAT type ~ fat32 spec (3.5)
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

  int flag = prompt();

  while (flag != EXIT) {
    if (flag == NOTFOUND) {
      printf("Error: Command Not Found\n");
    }
    flag = prompt();
  }

  umount();
  return 0;
}
