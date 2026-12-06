#include "../include/execute.h"
#include "../include/create.h"
#include "../include/nav.h"
#include "../include/remove.h"
#include "../include/read.h"
#include "../include/update.h"
#include "../include/extra_credit.h"
#include <string.h>
#include <stdlib.h>

// signal to exit program
#define EXIT -1
// signal that a command was matched successfully
#define SUCCESS 1
// signal that no commands were matched
#define NOTFOUND 0
#define forcmd(cmd) else if (strcmp(args->items[0], cmd) == 0)
#define params(cmd, msg)                                                       \
  printf("Error: %s does not match expected pattern: %s %s\n", cmd, cmd, msg)

extern int info();
extern void list_directory();
extern void change_directory(char *new_directory);

int run_command(tokenlist *args) {
  if (args->size == 0) {
    return NOTFOUND;
  }
  forcmd("exit") { return EXIT; }
  forcmd("info") {
    info();
    return SUCCESS;
  }
  forcmd("dump") {
    if (args->size == 2)
      dump(args->items[1]);
    else
      params("dump", "[file or directory name]");
    return SUCCESS;
  }
  forcmd("finfo") {
    if (args->size == 2)
      finfo(args->items[1]);
    else
      params("finfo", "[file or directory name]");
    return SUCCESS;
  }
  forcmd("ls") {
    list_directory();
    return SUCCESS;
  }
  forcmd("cd") {
    if (args->size == 2)
      change_directory(args->items[1]);
    else
      params("cd", "[new directory]");
    return SUCCESS;
  }
  forcmd("mkdir") {
    if (args->size == 2)
      mkdir(args->items[1]);
    else
      params("mkdir", "[new directory]");
    return SUCCESS;
  }
  forcmd("creat") {
    if (args->size == 2)
      creat(args->items[1]);
    else
      params("creat", "[new filename]");
    return SUCCESS;
  }
  forcmd("open") {
    if (args->size == 3) {
      open(args->items[1], args->items[2]);
    }
    else {
      params("open", "[filename]");
    }
    return SUCCESS;
  }
  forcmd("close") {
    if (args->size == 2) {
      close(args->items[1]);
    }
    else {
      params("close", "[filename]");
    }
    return SUCCESS;
  }
  forcmd("read") {
    if (args->size == 3) {
      if (args->items[2][0] == '-') {
        printf("Eat a dick");
      }
      else {
        read(args->items[1], strtoul(args->items[2], 0, 10));
      }
    }
    else {
      params("read", "[filename] [bytes to read]");
    }
    return SUCCESS;
  }
  forcmd("lseek") {
    if (args->size == 3) {
      if (args->items[2][0] == '-') {
        printf("Eat a dick");
      }
      else {
        lseek(args->items[1], strtoul(args->items[2], 0, 10));
      }
    }
    else {
      params("lseek", "[filename] [new offset]");
    }
    return SUCCESS;
  }
  forcmd("size") {
    if (args->size == 2) {
      size(args->items[1]);
    }
    else {
      params("size", "[filename]");
    }
    return SUCCESS;
  }
  forcmd("lsof") {
    lsof();
    return SUCCESS;
  }
  forcmd("rm") {
    if (args->size == 2)
      rm(args->items[1]);
    else
      params("rm", "[file to delete]");
    return SUCCESS;
  }
  forcmd("rmdir") {
    if (args->size == 2)
      removedir(args->items[1]);
    else
      params("rmdir", "[directory to delete]");
    return SUCCESS;
  }
  forcmd("mv") {
    if (args->size == 3)
        mv(args->items[1],args->items[2]);
    else
        params("mv", "[source file/dir] [ destination file/dir]");
    return SUCCESS;
  }
  forcmd("write") {
    if(args->size == 3)
        write(args->items[1],args->items[2]);
    else
        params("write","[filename] [string to write]");
    return SUCCESS;
  }
  return NOTFOUND;
}
