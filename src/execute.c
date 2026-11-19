#include "execute.h"

int run_command(tokenlist *args) {
  if (args->items[0] == "exit") {
    return -1;
  }
  return 0;
}
