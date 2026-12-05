#include "../include/update.h"
#include "../include/create.h"
#include "../include/read.h"
#include "../include/remove.h"
#include <string.h>

/*
 * Copies src[start .. end) into dst up to dst_cap bytes.
 * Returns bytes copied, or 0 on invalid arguments/bounds.
 */
size_t get_substring(const char *src, size_t src_len, size_t start, size_t end,
                     char *dst, size_t dst_cap) {
  if (src == NULL || dst == NULL || start >= end || end > src_len ||
      dst_cap == 0) {
    return 0;
  }

  size_t slice_len = end - start;
  if (slice_len > dst_cap) {
    slice_len = dst_cap;
  }

  memcpy(dst, src + start, slice_len);
  return slice_len;
}

bool find_file_or_directory(FILE *fp, char *name, SNDE *result,
                            unsigned int *offset) {
  if (find_entry(fp, name, false, result, offset)) {
    return true;
  }
  if (find_entry(fp, name, true, result, offset)) {
    return true;
  }
  return false;
}

// move directory/file to new directory/file
void mv(char *source, char *dest) {
  FILE *fp = fopen(fname, RW);

  if (fp == NULL) {
    printf("Error opening iso file");
    return;
  }

  SNDE result;              // source short name file directory
  SNDE result_dest;         // destination short name file directory
  unsigned int offset;      // offset in file for source
  unsigned int offset_dest; // offset in file for dest

  if (find_file_or_directory(fp, source, &result, &offset)) {
    if (find_file_or_directory(fp, dest, &result_dest, &offset_dest)) {
      if (result.DIR_Attr & ATTR_DIRECTORY &&
          !(result_dest.DIR_Attr & ATTR_DIRECTORY)) {
        printf("Error: Cannot move directory to file");
      } else if (result.DIR_Attr & ATTR_DIRECTORY &&
                 !removedir((char *)result_dest.DIR_Name)) {
        printf("Error: destination directory is not empty");
      } else {
        strncpy((char *)result.DIR_Name, (char *)result_dest.DIR_Name, 11);
        remove_orphan(fp, result, offset);
        fseek(fp, offset_dest, SEEK_SET);
        fwrite(&result, sizeof(SNDE), 1, fp);
      }
    } else {
      printf("Destination File/Directory Non-Existant");
    }
  } else {
    printf("Source File/Directory Non-Existant");
  }

  fclose(fp);
}

void write(char *source, char *data) {
  FILE *fp = fopen(fname, RW);
  SNDE entry;
  unsigned int entry_offset;
  bool found = find_entry(fp, source, true, &entry, &entry_offset);
  if (!found) {
    printf("File %s not found\n", source);
    fclose(fp);
    return;
  }
  if (entry.DIR_Attr == ATTR_DIRECTORY) {
    printf("File %s is a directory\n", source);
    fclose(fp);
    return;
  }
  int target = -1;
  for (int i = 0; i < 10; ++i) {
    if (strcmp(source, open_file_table[i].name) == 0 &&
        strcmp(path, open_file_table[i].path) == 0) {
      target = i;
    }
  }
  if (target == -1) {
    printf("File %s not opened in current directory.\n", source);
    fclose(fp);
    return;
  }
  if (open_file_table[target].mode != w || open_file_table[target].mode != rw) {
    printf("File %s is not opened in write mode.", source);
    fclose(fp);
    return;
  }
  fclose(fp);

  int data_len = strlen(data) - 2;
  char DATA[data_len];
  get_substring(data, strlen(data), 1, strlen(data) - 1, DATA, data_len);

  unsigned int remainder =
      BytesPerClus - (open_file_table[target].offset % BytesPerClus);
  unsigned int write_idx;
  if (data_len <= remainder) {
    fwrite(DATA, sizeof(char), data_len, open_file_table[target].o_fp);
    open_file_table[target].offset += data_len;
  } else {
    fwrite(DATA, sizeof(char), remainder, open_file_table[target].o_fp);
    open_file_table[target].offset += remainder;
    fpToNextClus(open_file_table[target].o_fp);

    write_idx = remainder - 1;
  }
  // while (write_idx < data_len) {
  //     if ()
  // }
}
