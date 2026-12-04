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
void removedir(char *dirname) {
  FILE *fp = fopen(fname, RW);
  unsigned int count;
  unsigned int offset;

  uppercase(dirname);

  SNDE dir_entry;

  bool dir = find_entry(fp, dirname, true, &dir_entry, &offset);

  if (dir == false) {
    printf("Error: directory non-existant\n");
    fclose(fp);
    return;
  }

  SNDE *entries = get_directory_entries(fp, FstClus(dir_entry), &count);

  // emptiness check
  for (int i = 0; i < count; ++i) {
    if (entries[i].DIR_Name[0] != '.') {
      printf("Error: directory is not empty.\n");
      fclose(fp);
      free(entries);
      return;
    }
  }

  free(entries);

  freeCluster(FstClus(dir_entry));

  remove_orphan(fp, dir_entry, offset);

  fclose(fp);
}
