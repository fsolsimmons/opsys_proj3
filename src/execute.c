#include "../include/execute.h"
#include <string.h>

int run_command(tokenlist *args) {
  if (strcmp(args->items[0], "exit") == 0) {
    return -1;
  }
  return 0;
}
