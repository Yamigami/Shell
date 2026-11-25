#include <stdio.h>
#include <stdlib.h>
#include <windows.h>

#include "parser.h"
#include "executor.h"
#include "console.h"

/*
 * @brief Loop is divided into three parts: read, split and execute.
 */
void shell_loop(void)
{
  char *line;
  char **args;
  int status;

  do{
    char cwd[1024];
    GetCurrentDirectoryA(1024, cwd);
    printf("%s> ", cwd);
    line = shell_read_line();
    args = shell_split_line(line);
    status = shell_execute(args);

    free(line);
    free(args);
  } while (status);
}

int main(int argc, char **argv)
{
  // Load config files, if any.
  initConsole();
  // Run command loop.
  shell_loop();

  // Perform any shutdown/cleanup.

  return EXIT_SUCCESS;
}
