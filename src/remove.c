// commands for deleting files / directories
#include "../include/remove.h"
#include "../include/create.h"

// removes a single entry and clears all of its data if it has any
void remove_orphan(FILE *fp, SNDE orphan, unsigned int orphan_offset) {
  unsigned int data = FstClus(orphan);

  while (data >= 2 && data < MaxValidClusInclRes) {
    unsigned int next = nextCluster(data) & hi4BitMask;
    freeCluster(data);
    data = next;
  }

  orphan.DIR_Name[0] = 0xE5;
  unsigned long orig_pos = ftell(fp);
  fseek(fp, orphan_offset, SEEK_SET);
  fwrite(&orphan, sizeof(SNDE), 1, fp);
  fseek(fp, orig_pos, SEEK_SET);

  unsigned int dir_cluster = currentCluster;
  unsigned int prev = 0;

  // locate cluster that the entry is in and check if it is empty
  while (dir_cluster >= 2 && dir_cluster < MaxValidClusInclRes) {
    //    printf("CHecking cluster %i\n", dir_cluster);
    // calc offset in bytes to compare to orphan
    unsigned int cluster_offset =
        SecToBytes(FirstDataSec + (dir_cluster - 2) * bpb.BPB_SecPerClus);
    // check if orphan is in that cluster
    if (orphan_offset >= cluster_offset &&
        orphan_offset < cluster_offset + BytesPerClus) {
      //    printf("Found entry cluster\n");
      if (prev == 0)
        return; // can't free first cluster
      fseek(fp, cluster_offset, SEEK_SET);
      for (int i = 0; i < BytesPerClus / sizeof(SNDE); ++i) {
        //    printf("checking entries\n");
        SNDE entry;
        if (!fread(&entry, sizeof(SNDE), 1, fp)) {
          fseek(fp, orig_pos, SEEK_SET);
          return;
        }
        if (entry.DIR_Name[0] != 0xE5 && entry.DIR_Name[0] != 0x00) {
          fseek(fp, orig_pos, SEEK_SET);
          return;
        }
      }
      // printf("removing cluster cuz directory is empty\n");
      //  write next cluster to previous cluster
      uint32_t next = nextCluster(dir_cluster);
      freeCluster(dir_cluster);
      fseek(fp, SecToBytes(FirstFatSec) + prev * sizeof(uint32_t), SEEK_SET);
      fwrite(&next, sizeof(uint32_t), 1, fp);
    }
    prev = dir_cluster;
    dir_cluster = nextCluster(dir_cluster);
  }
  fseek(fp, orig_pos, SEEK_SET);
}

// finds and deletes file with name filename
void rm(char *filename) {
  FILE *fp = fopen(fname, RW);

  SNDE entry;
  unsigned int entry_offset;
  bool found = find_entry(fp, filename, false, &entry, &entry_offset);

  if (found == false)
    printf("File not found: %s\n", filename);
  else {
    remove_orphan(fp, entry, entry_offset);
  }

  fclose(fp);
}

// finds and deletes an empty directory with name dirname
bool removedir(char *dirname) {
  FILE *fp = fopen(fname, RW);
  unsigned int count;
  unsigned int offset;

  uppercase(dirname);

  SNDE dir_entry;

  bool dir = find_entry(fp, dirname, true, &dir_entry, &offset);

  if (dir == false) {
    printf("Error: directory non-existant\n");
    fclose(fp);
    return false;
  }

  SNDE *entries = get_directory_entries(fp, FstClus(dir_entry), &count);

  // emptiness check
  for (int i = 0; i < count; ++i) {
    if (entries[i].DIR_Name[0] != '.') {
      printf("Error: directory is not empty.\n");
      fclose(fp);
      free(entries);
      return false;
    }
  }

  free(entries);

  freeCluster(FstClus(dir_entry));

  remove_orphan(fp, dir_entry, offset);

  fclose(fp);

  return true;
}
