#include "../include/read.h"
#include "../include/create.h"
#include <math.h>

void read(char* filename, unsigned long size) {
    //unsigned int original_size = size;
    FILE *fp = fopen(fname, RW);
    SNDE entry;
    unsigned int entry_offset;
    bool found = find_entry(fp, filename, true, &entry, &entry_offset);
    if (!found) {
        printf("File %s not found\n", filename);
        fclose(fp);
        return;
    }
    if (entry.DIR_Attr == ATTR_DIRECTORY) {
        printf("File %s is a directory\n", filename);
        fclose(fp);
        return;
    }
    int target = -1;
    for (int i = 0; i < 10; ++i) {
        if (strcmp(filename, open_file_table[i].name) == 0 &&
            strcmp(path, open_file_table[i].path) == 0) {
            target = i;
            }
    }
    if (target == -1) {
        printf("File %s not opened in current directory.\n", filename);
        fclose(fp);
        return;
    }
    if (open_file_table[target].mode != r || open_file_table[target].mode != rw) {
        printf("File %s is not opened in read mode.", filename);
        fclose(fp);
        return;
    }
    fclose(fp);

    //Remaining readable bytes in cluster from current offset
    unsigned int remainder = BytesPerClus - (open_file_table[target].offset % BytesPerClus);

    if (size < remainder) {
        fread(stdout, 1, size, open_file_table[target].o_fp);
        open_file_table[target].offset += size;
        fclose(fp);
        return;
    }
    else {
        fread(stdout, 1, remainder, open_file_table[target].o_fp);
        size -= remainder;
        open_file_table[target].offset += remainder;
        fpToNextClus(open_file_table[target].o_fp);

    }
    //I am removing the
    //nextCluster(ftellCluster(open_file_table[target].o_fp)) != MaxValidClusInclRes
    //condition since it might not work
    while (size > 0) {
        if (size > BytesPerClus &&
            open_file_table[target].offset + BytesPerClus < open_file_table[target].entry.DIR_FileSize) {
            fread(stdout, 1, BytesPerClus, open_file_table[target].o_fp);
            fpToNextClus(open_file_table[target].o_fp);

            open_file_table[target].offset += BytesPerClus;
            size -= BytesPerClus;
        }
        else if (size <= BytesPerClus &&
            open_file_table[target].offset + size <= open_file_table[target].entry.DIR_FileSize) {
            fread(stdout, 1, size, open_file_table[target].o_fp);

            open_file_table[target].offset += size;
            size -= size;
            //done reading and before EOF!
        }
        else {//case where size is larger than the remainder of the file
            remainder = open_file_table[target].entry.DIR_FileSize - open_file_table[target].offset;
            fread(stdout, 1, remainder, open_file_table[target].o_fp);

            open_file_table[target].offset += remainder;
            size -= remainder;
            break;
        }
    }
    if (size > 0) {
        printf("error: reached end of file");
    }

}

void lseek(char* filename, unsigned long offset) {
    //want to do an fseek call like fseek(open_file_table[target].o_fp, LOCATION, SEEK_SET)
    //where LOCATION is in the cluster which the offset of the file is located
    //in other words, accounting for fragmented clusters

    //check for file in open file table
    int target = -1;
    for (int i = 0; i < 10; ++i) {
        if (strcmp(filename, open_file_table[i].name) == 0) {
            target = i;
            //prioritize cwd file by searching for a path match as well
            if (strcmp(path, open_file_table[i].path) == 0) {
                break;
            }
        }
    }
    //File isn't in open file table
    if (target == -1) {
        //Check if the file even exists in CWD
        FILE *fp = fopen(fname, RW);
        SNDE entry;
        unsigned int entry_offset;
        bool found = find_entry(fp, filename, true, &entry, &entry_offset);
        if (!found) {
            printf("File %s does not exist in cwd.\n", filename);
            fclose(fp);
            return;
        }
        //ok, it exists, but it isn't open
        printf("File %s not opened in current directory.\n", filename);
        fclose(fp);
        return;
    }

    unsigned int file_size = open_file_table[target].entry.DIR_FileSize;

    if (offset > open_file_table[target].entry.DIR_FileSize) {
        printf("Offset %d is larger than file size %d", offset,
            open_file_table[target].entry.DIR_FileSize);
        //set offset to EOF
        open_file_table[target].offset = open_file_table[target].entry.DIR_FileSize - 1;

        //putting the file pointer to the start of the file
        fseek(open_file_table[target].o_fp, open_file_table[target].start_pos, SEEK_SET);
        //get cluster number?
        unsigned int clusterPos = ftellCluster(open_file_table[target].o_fp);
        while (clusterPos >= 2 && clusterPos < MaxValidClusInclRes) {
            clusterPos = nextCluster(clusterPos);
        }
        unsigned int clusterBase = dataClusPos(clusterPos);
        fseek(open_file_table[target].o_fp, clusterBase + (file_size % BytesPerClus - 1), SEEK_SET);

        //old method
        // int clusters = file_size / BytesPerClus;
        // for (int i = 1; i < clusters; ++i) {
        //     clusterPos = nextCluster(clusterPos);
        // }
        // unsigned int location = dataClusPos(clusterPos);
        // fseek(open_file_table[target].o_fp, location + (file_size % BytesPerClus - 1), SEEK_SET);

    }

    //putting the file pointer to the start of the file
    fseek(open_file_table[target].o_fp, open_file_table[target].start_pos, SEEK_SET);

    unsigned int clusterPos = ftellCluster(open_file_table[target].o_fp);
    int TargetClusNum = offset / BytesPerClus;
    for (int i = 1; i < TargetClusNum; ++i) {
        clusterPos = nextCluster(clusterPos);
    }
    unsigned int clusterBase = dataClusPos(clusterPos);
    fseek(open_file_table[target].o_fp, clusterBase + (offset % BytesPerClus), SEEK_SET);

    open_file_table[target].offset = offset;
}

void open(char *filename, char* mode) {

    //check if file open already
    for (int i = 0; i < 10; ++i) {
        if (strcmp(open_file_table[i].name, filename) == 0 &&
            strcmp(path, open_file_table[i].path) == 0) {
            printf("File %s already open\n", filename);
            return;
        }
    }
    //check if the table is full
    int empty_slot = -1;
    for (int i = 0; i < 10; ++i) {
        if (open_file_table[i].valid == false) {
            empty_slot = i;
            break;
        }
    }
    if (empty_slot == -1) {
        printf("Open file table is full.\n");
        return;
    }

    FILE *fp = fopen(fname, RW);
    SNDE entry;
    unsigned int entry_offset;
    bool found = find_entry(fp, filename, true, &entry, &entry_offset);
    if (!found) {
      printf("File %s does not exist in cwd.\n", filename);
      fclose(fp);
      return;
    }
    // ok, it exists, but it isn't open
    printf("File %s not opened in current directory.\n", filename);
    fclose(fp);
    return;
  }

  unsigned int file_size = open_file_table[target].entry.DIR_FileSize;

  if (offset > open_file_table[target].entry.DIR_FileSize) {
    printf("Offset %d is larger than file size %d", offset,
           open_file_table[target].entry.DIR_FileSize);
    // set offset to EOF
    open_file_table[target].offset =
        open_file_table[target].entry.DIR_FileSize - 1;

    // putting the file pointer to the start of the file
    fseek(open_file_table[target].o_fp, open_file_table[target].start_pos,
          SEEK_SET);
    // get cluster number?
    unsigned int clusterPos = ftellCluster(open_file_table[target].o_fp);
    while (clusterPos >= 2 && clusterPos < MaxValidClusInclRes) {
      clusterPos = nextCluster(clusterPos);
    }
    unsigned int clusterBase = dataClusPos(clusterPos);
    fseek(open_file_table[target].o_fp,
          clusterBase + (file_size % BytesPerClus - 1), SEEK_SET);

    // old method
    //  int clusters = file_size / BytesPerClus;
    //  for (int i = 1; i < clusters; ++i) {
    //      clusterPos = nextCluster(clusterPos);
    //  }
    //  unsigned int location = dataClusPos(clusterPos);
    //  fseek(open_file_table[target].o_fp, location + (file_size % BytesPerClus
    //  - 1), SEEK_SET);
  }

  // putting the file pointer to the start of the file
  fseek(open_file_table[target].o_fp, open_file_table[target].start_pos,
        SEEK_SET);

  unsigned int clusterPos = ftellCluster(open_file_table[target].o_fp);
  int TargetClusNum = offset / BytesPerClus;
  for (int i = 1; i < TargetClusNum; ++i) {
    clusterPos = nextCluster(clusterPos);
  }
  unsigned int clusterBase = dataClusPos(clusterPos);
  fseek(open_file_table[target].o_fp, clusterBase + (offset % BytesPerClus),
        SEEK_SET);

  open_file_table[target].offset = offset;
}

    fseek(fp, entry_offset, SEEK_SET);
    OPEN_FILE opening_file = {
        .valid = true, .entry = entry, .o_fp = fp, .index = empty_slot, .start_pos = entry_offset,
        .name = filename, .mode = file_mode, .offset = 0, .path = path
    };
    open_file_table[empty_slot] = opening_file;
    printf("opened %s\n", filename);

    //I don't think we close fp here since it's been saved into the open file table?

  // Check if mode conflicts with file attribute READ_ONLY
  if (entry.DIR_Attr == ATTR_READ_ONLY && (file_mode == w || file_mode == rw)) {
    printf("File %s is read-only\n", filename);
    fclose(fp);
    return;
  }

  fseek(fp, entry_offset, SEEK_SET);
  // OPEN_FILE opening_file = {
  //   .valid = true, .entry = entry, .o_fp = fp, .index = empty_slot,
  //   .start_pos = entry_offset
  //.name = filename, .mode = file_mode, .offset = 0, .path = path
  //};
  // open_file_table[empty_slot] = opening_file;
  printf("opened %s\n", filename);

  // I don't think we close fp here since it's been saved into the open file
  // table?
}

void close(char *filename) {

  FILE *fp = fopen(fname, RW);
  SNDE entry;
  unsigned int entry_offset;
  bool found = find_entry(fp, filename, true, &entry, &entry_offset);
  if (!found) {
    printf("File %s does not exist in cwd.\n", filename);
    fclose(fp);
    return;
  }

  int target = -1;
  for (int i = 0; i < 10; ++i) {
    if (strcmp(filename, open_file_table[i].name) == 0 &&
        strcmp(path, open_file_table[i].path) == 0) {
      target = i;
    }
  }
  if (target == -1) {
    printf("File %s not opened in current directory.\n", filename);
    fclose(fp);
    return;
  }

  // close file pointer for file and set pointer to null
  fclose(open_file_table[target].o_fp);
  open_file_table[target].o_fp = NULL;

  open_file_table[target].valid = false;
  memset(&open_file_table[target].entry, 0, sizeof(SNDE));
  open_file_table[target].start_pos = 0;
  open_file_table[target].index = 0;
  open_file_table[target].name = NULL;
  open_file_table[target].mode = 0;
  open_file_table[target].offset = 0;
  open_file_table[target].path = NULL;
  printf("closed %s\n", filename);

  fclose(fp);
}

void lsof() {
  printf("%6s %11s %11s %11s %s \n", "INDEX", "NAME", "MODE", "OFFSET", "PATH");
  for (int i = 0; i < 10; ++i) {
    if (open_file_table[i].valid == true) {
      char *mode = 0;
      switch (open_file_table[i].mode) {
      case r:
        mode = "r";
        break;
      case w:
        mode = "w";
        break;
      case rw:
        mode = "rw";
        break;
      default:
        mode = "";
        break;
      }
      printf("%6d %11s %11s %11d %s \n", open_file_table[i].index,
             open_file_table[i].name, mode, open_file_table[i].offset,
             open_file_table[i].path);
    }
  }
}

void size(char *filename) {
  FILE *fp = fopen(fname, RW);
  SNDE entry;
  unsigned int entry_offset;
  bool found = find_entry(fp, filename, true, &entry, &entry_offset);
  if (!found) {
    printf("File %s does not exist in cwd.\n", filename);
  }
  printf("%d %s", entry.DIR_FileSize, filename);
}
