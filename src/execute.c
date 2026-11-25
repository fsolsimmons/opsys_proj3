#include "../include/execute.h"
#include <string.h>

#define EXIT -1
#define forcmd(cmd) else if (strcmp(args->items[0], cmd) == 0 )

extern int info();

int run_command(tokenlist *args) {
    if (args->size == 0) { return 0; }
    forcmd("exit") { return EXIT; }
    forcmd("info") { info(); }
    return 0;
}
