#include "../include/execute.h"
#include <string.h>

#define EXIT -1
#define forcmd(cmd) else if (strcmp(args->items[0], cmd) == 0)

extern int info();
extern void list_directory();
extern void change_directory(char *new_directory);
extern void creat(char*);
extern void mkdir(char*);

int run_command(tokenlist *args) {
  if (args->size == 0) {
    return 0;
  }
  forcmd("exit") { return EXIT; }
  forcmd("info") { info(); }
  forcmd("ls") { list_directory(); }
  forcmd("cd") {
    if (args->size == 2)
      change_directory(args->items[1]);
  }
  forcmd("mkdir") {
    if (args->size == 2)
      mkdir(args->items[1]);
  }
  forcmd("creat") {
    if (args->size == 2)
      creat(args->items[1]);
  }
  return 0;
}
