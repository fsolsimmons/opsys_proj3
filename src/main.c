#include "../include/execute.h"
#include "../include/fat32.h"
#include "../include/lexer.h"
#include <stdio.h>
#include <string.h>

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
void list_cluster(unsigned int cluster) {
  FILE *fp = fopen(fname, RW);

  unsigned int count;

  SNDE *entries = get_directory_entries(fp, cluster, &count);

  // printf("Current cluster: %u\n", currentCluster);
  // printf("Entry Count: %u\n", count);

  if (entries) {
    printf("THIS IS PRINTING CLUSTER %u\n",cluster);
    fflush(stdout);
    char name[13];
    for (unsigned int i = 0; i < count; ++i) {
      //printf("before char initialization");
      //printf("ran name function on entry %u",i);
      fflush(stdout);
      fix_short_name(entries[i].DIR_Name, name);
      printf("%s\n", name);
    }

    free(entries);
  } else {
    printf("Issue loading Directory");
  }

  fclose(fp);
}

void list_directory() {
    FILE *fp = fopen(fname, RW);
    
    uint32_t* table = fat(fp, FirstFatSec);

    fclose(fp);

    if(table == NULL) return;

    unsigned int cluster = currentCluster;
    printf("Retrieving file directory for directory starting at cluster %u\n",cluster);
    printf("Entries in table: %u\n", MaxValidClusInclRes);
    printf("FAT32 table entry at current cluster: %x\n",table[cluster]);
    uint32_t next_clus;
    do {
        next_clus = table[cluster];
        list_cluster(cluster);
        cluster++;
    } while (cluster <= MaxValidClusInclRes && next_clus < 0xFFFFFF8); 
}

// change current directory
void change_directory(char *new_directory) {
  if (new_directory == NULL) {
    printf("Usage: cd <directory>\n");
    return;
  }

  // short circuit back to root
  if (strcmp(new_directory, "/") == 0) {
    currentCluster = bpb.BPB_RootClus;
    path[0] = '\0';
    return;
  }

  if (strcmp(new_directory, ".") == 0)
    return;

  FILE *fp = fopen(fname, RW);

  unsigned int cluster = find_directory(fp, currentCluster, new_directory);

  fclose(fp);

  if (cluster == 0) {
    printf("Directory non-existant\n");
    return;
  }

  currentCluster = cluster;

  // funny string replacement stuff for path
  if (strcmp(new_directory, "..") == 0) {
    char *last_slash = strrchr(path, '/');

    if (last_slash != NULL)
      // legit just terminate string at last slash
      // maybe not good practice
      *last_slash = '\0';
    else
      path[0] = '\0';

    return;
  }

  // allocate new path that is current path + new directory + / + \0
  char *new_path = malloc(strlen(path) + strlen(new_directory) + 2);

  sprintf(new_path, "%s%s%s", path, strlen(path) > 0 ? "/" : "", new_directory);

  //printf("made it to fixing path state");
  //fflush(stdout);
  free(path);

  path = new_path;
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
