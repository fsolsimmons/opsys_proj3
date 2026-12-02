// helper functions for FAT32 nonsense
#include "fat32.h"

bool is_valid_entry(SNDE entry) {
  if (entry.DIR_Name[0] == 0x00 || entry.DIR_Name[0] == 0xE5)
    return false;
  return true;
}

// FILENAMEEXT -> FILENAME.EXT
bool fix_short_name(char *input, unsigned char output[13]) {
  memset(output, ' ', 13);

  // printf("entered fix short name\n");
  // fflush(stdout);
  char name[9];
  memset(name, ' ', 9);
  char ext[4];
  memset(ext, ' ', 4);

  // printf("name should be: %.8s, ext should be: %.11s\n",input,input);
  // fflush(stdout);
  strncpy((char *)name, input, 8);
  strncpy((char *)ext, input + 8, 3);

  name[8] = '\0';
  ext[3] = '\0';

  // printf("made it past strncpy\n");
  // printf("name: %s, ext: %s\n",name,ext);
  // fflush(stdout);

  for (int i = 7; i >= 0; i--) {
    if (name[i] != ' ') {
      name[i + 1] = '\0';
      break;
    }

    if (i == 0)
      name[i] = '\0';
  }

  // printf("removed trailing spaces in name\n");
  // fflush(stdout);

  for (int i = 2; i >= 0; i--) {
    if (ext[i] != ' ') {
      ext[i + 1] = '\0';
      break;
    }

    if (i == 0)
      ext[i] = '\0';
  }

  // printf("removed trailing spaces in extension\n");
  // fflush(stdout);

  strcpy((char *)output, (char *)name);

  if (strlen(ext) != 0) {
    strcat((char *)output, ".");
    strcat((char *)output, (char *)ext);
  }

  // printf("fixed name: %s\n",output);
  // fflush(stdout);

  return true;
}

// returns an array of short name directory entries at the given cluster where
// count is array length
SNDE *get_cluster_entries(FILE *fp, unsigned int cluster, unsigned int *count) {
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
  // printf("FAT table retrieval for sector %u\n", sector);
  long orig_pos = ftell(fp);

  if (orig_pos == -1)
    return NULL;

  unsigned int entries = MaxValidClusInclRes;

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
  // printf("FAT table retrieval successful\n");
  return result;
}

// returns an array of size "capacity" of short name directory entries at the
// directory that begins at cluster "start"
SNDE *get_directory_entries(FILE *fp, unsigned int start,
                            unsigned int *capacity) {
  *capacity = 0;

  SNDE *result = NULL;
  unsigned int count;

  uint32_t *table = fat(fp, FirstFatSec);

  if (table == NULL)
    return NULL;

  do {
    // printf("getting cluster %u\n", start);
    // fflush(stdout);
    SNDE *entries = get_cluster_entries(fp, start, &count);
    // printf("# entries found: %u\n", count);
    // fflush(stdout);
    start = table[start];
    *capacity += count;
    SNDE *temp = (SNDE *)malloc(*capacity * sizeof(SNDE));
    if (result != NULL) {
      for (int i = 0; i < *capacity - count; ++i) {
        temp[i] = result[i];
      }
    }
    for (int i = 0; i < count; ++i) {
      temp[*capacity - count + i] = entries[i];
    }
    free(entries);
    free(result);
    result = temp;
  } while (start <= MaxValidClusInclRes);

  free(table);

  return result;
}

// finds a directory of a given name in a directory starting at the given
// cluster
unsigned int find_directory(FILE *fp, unsigned int cluster,
                            unsigned char *name) {
  unsigned int count;
  SNDE *entries = get_directory_entries(fp, cluster, &count);

  if (entries == NULL)
    return 0;

  for (unsigned int i = 0; i < count; ++i) {
    unsigned char temp[13];

    fix_short_name((char *)entries[i].DIR_Name, temp);

    // printf("searching for %s, found %s\n", name, temp);

    if (!(entries[i].DIR_Attr & ATTR_DIRECTORY))
      continue;

    if (strcmp((char *)temp, (char *)name) == 0) {
      unsigned int result =
          ((unsigned int)entries[i].DIR_FstClusHI << 16) |
          entries[i].DIR_FstClusLO; // OR the highest and lowest word of first
                                    // data cluster number for the entry
      free(entries);
      // .. going to root seems to return 0 so this corrects that
      return result == 0 ? bpb.BPB_RootClus : result;
    }
  }

  free(entries);
  return 0;
}
