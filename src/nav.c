// navigation commands
#include "../include/nav.h"

// lists files and directories in the current directory
void list_directory() {
  FILE *fp = fopen(fname, RW);

  unsigned int count;

  SNDE *entries = get_directory_entries(fp, currentCluster, &count);

  // printf("Current cluster: %u\n", currentCluster);
  // printf("Entry Count: %u\n", count);

  if (entries) {
    // printf("THIS IS PRINTING CLUSTER %u\n",cluster);
    // fflush(stdout);
    char name[13];
    for (unsigned int i = 0; i < count; ++i) {
      // printf("before char initialization");
      // printf("ran name function on entry %u",i);
      fflush(stdout);
      fix_short_name((char*)entries[i].DIR_Name, name);
      printf("%s\n", name);
    }

    free(entries);
  } else {
    printf("Issue loading Directory\n");
  }

  fclose(fp);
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

  for (int i = 0; i < strlen(new_directory); ++i) {
    new_directory[i] = toupper(new_directory[i]);
  }

  FILE *fp = fopen(fname, RW);

  unsigned int cluster = find_directory(fp, currentCluster, (unsigned char*)new_directory);

  fclose(fp);

  if (cluster == 0) {
    printf("Directory non-existant\n");
    return;
  }

  currentCluster = cluster;

  // temporarily remove leading slash to do .. math
  path[strlen(path) - 1] = '\0';

  // funny string replacement stuff for path
  if (strcmp(new_directory, "..") == 0) {
    char *last_slash = strrchr(path, '/');

    if (last_slash != NULL)
      // legit just terminate string at last slash
      // maybe not good practice
      *(last_slash + 1) = '\0';
    else
      path[0] = '\0';

    return;
  }

  // allocate new path that is current path + / + new directory + / + \0
  char *new_path = malloc(strlen(path) + strlen(new_directory) + 3);

  sprintf(new_path, "%s%s%s%s", path, strlen(path) > 0 ? "/" : "",
          new_directory, "/");

  // printf("made it to fixing path state");
  // fflush(stdout);
  free(path);

  path = new_path;
}
