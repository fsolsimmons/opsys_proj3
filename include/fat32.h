// helper functions for FAT32 nonsense
#include "bpb.h"
#include "snde.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern BPB bpb;

bool is_valid_entry(SNDE entry) {
  if (entry.DIR_Name[0] == 0x00 || entry.DIR_Name[0] == 0xE5)
    return false;
  return true;
}

bool fix_short_name(char *input, unsigned char output[13]) {
  memset(output, ' ', 13);

  bool ext = false;

  for (unsigned int i = 0; i < 11; i++) {
    if (input[i] == ' ' && !ext) {
      ext = true;
      i = 8;
    }

    if (input[i] == ' ' && ext) {
      output[i] = '\0';
      break;
    }

    if (!ext)
      output[i] = input[i];
    else
      output[i + 1] = input[i];

    if (i == 11)
      output[i + 2] = '\0';
  }

  if (strlen(output) > 8) {
    output[8] = '.';
  }

  return true;
}

SNDE *get_directory_entries(FILE *fp, unsigned int cluster,
                            unsigned int *count) {
  long orig_pos = ftell(fp);

  unsigned int size = BytesPerClus;
  unsigned int offset =
      SecToBytes(FirstDataSec + (cluster - 2) * bpb.BPB_SecPerClus);

  // printf("Cluster: %u\n", cluster);
  // printf("FirstDataSec: %u\n", FirstDataSec);
  // printf("Calculated offset: %u\n", offset);

  fseek(fp, offset, SEEK_SET);

  // printf("Actual file position: %ld\n", ftell(fp));

  SNDE *result = malloc(size);

  *count = 0;

  for (unsigned int i = 0;
       i < (bpb.BPB_BytsPerSec * bpb.BPB_SecPerClus) / sizeof(SNDE); ++i) {
    SNDE entry;

    if (fread(&entry, sizeof(SNDE), 1, fp) != 1) {
      free(result);
      fseek(fp, orig_pos, SEEK_SET);
      return NULL;
    }

    // printf("Entry: %.11s (attr: 0x%02X)\n", entry.DIR_Name, entry.DIR_Attr);

    if (entry.DIR_Attr & ATTR_LONG_NAME)
      continue;

    if (entry.DIR_Attr & ATTR_VOLUME_ID)
      continue;

    if (!is_valid_entry(entry))
      continue;

    result[*count] = entry;
    (*count)++;
  }

  fseek(fp, orig_pos, SEEK_SET);

  return result;
}

// PLEASE FREE THE TABLE WHEN YOU ARE DONE
// TODO: expand this to read multiple cluster long FATs
uint32_t *fat(FILE *fp, unsigned int sector) {

  long orig_pos = ftell(fp);

  if (orig_pos == -1)
    return NULL;

  unsigned int entries = EntriesPerFat;

  uint32_t *result = malloc(entries * sizeof(uint32_t));

  // does dynamic memory allocation even exist?
  if (result == NULL)
    return NULL;

  // move file pointer to the sector
  fseek(fp, sector * bpb.BPB_BytsPerSec, SEEK_SET);

  // read all the entries from the sector's FAT into the output
  // free and dump table if # entries doesn't match expected
  if (fread(result, sizeof(uint32_t), entries, fp) != entries) {
    free(result);
    fseek(fp, orig_pos, SEEK_SET);
    return NULL;
  }

  // first four bits are reserved so bit masking them out
  for (unsigned int i = 0; i < entries; ++i) {
    result[i] &= 0x0FFFFFFF;
  }

  fseek(fp, orig_pos, SEEK_SET);

  return result;
}

unsigned int find_directory(FILE *fp, unsigned int cluster, char *name) {
  unsigned int count;
  SNDE *entries = get_directory_entries(fp, cluster, &count);

  if (entries == NULL)
    return 0;

  for (unsigned int i = 0; i < count; ++i) {
    if (!is_valid_entry(entries[i]))
      continue;

    unsigned char temp[13];

    fix_short_name((char *)entries[i].DIR_Name, temp);

    if (strncmp(temp, name, 8) == 0 && (entries[i].DIR_Attr & ATTR_DIRECTORY)) {
      unsigned int result =
          ((unsigned int)entries[i].DIR_FstClusHI << 16) |
          entries[i].DIR_FstClusLO; // OR the highest and lowest word of first
                                    // data cluster number for the entry

      free(entries);
      return result;
    }
  }

  free(entries);
  return 0;
}
