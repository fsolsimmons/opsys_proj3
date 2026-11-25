#include "../include/execute.h"
#include "../include/lexer.h"
#include <stdio.h>

void open_file(char *filename) {
  // TODO: implement file opening here
  // and error message for if file doesn't exist

  char *path = "";

  while (1) {
    printf("%s/%s>", filename, path);
    tokenlist *tokens = get_command();
    int result = run_command(tokens);
    free_tokens(tokens);
    if (result == -1)
      break;
  }
}

int main(int argc, char **argv) {
  if (argc != 2) {
    printf("Error: No FAT32 File provided, expected: ./filesys [FAT32 ISO]");
    return 1;
  }

  open_file(argv[1]);

  return 0;
}
