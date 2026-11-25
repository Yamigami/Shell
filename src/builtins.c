#include "builtins.h"
#include "console.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

// Function prototypes for built-in commands
static int shell_cd(char **args);
static int shell_help(char **args);
static int shell_exit(char **args);
static int shell_ls(char **args);
static int shell_mkdir(char **args);
static int shell_rmdir(char **args);
static int shell_clear(char **args);
static int shell_touch(char **args);

const char *builtin_str[] = {
  "cd",
  "help",
  "exit",
  "ls",
  "mkdir",
  "rmdir",
  "clear",
  "touch"
};

int (*builtin_func[]) (char **) = {
  &shell_cd,
  &shell_help,
  &shell_exit,
  &shell_ls,
  &shell_mkdir,
  &shell_rmdir,
  &shell_clear,
  &shell_touch
};

int shell_num_builtins() {
  return sizeof(builtin_str) / sizeof(const char *);
}

int shell_run_builtin(char **args) {
  for (int i = 0; i < shell_num_builtins(); i++) {
    if (strcmp(args[0], builtin_str[i]) == 0) {
      return (*builtin_func[i])(args);
    }
  }
  return -1; // Not a built-in command
}

/*Shell commands - Start*/
/*----------------------------------------------------------------------------------------------*/
int shell_cd(char **args)
{
  if (args[1] == NULL) {
    fprintf(stderr, "shell: expected argument to \"cd\"\n");
  } else {
    if (!SetCurrentDirectoryA(args[1])) {
      perror("shell");
    }
  }
  return 1;
}

int shell_help(char **args)
{
  (void)args; // Suppress unused parameter warning
  int i;
  printf("Simple Shell\n");
  printf("Type program names and arguments, and hit enter.\n");
  printf("The following are built in:\n");

  for (i = 0; i < shell_num_builtins(); i++) {
    printf("  %s\n", builtin_str[i]);
  }

  printf("Use the man command for information on other programs.\n");
  return 1;
}

int shell_exit(char **args)
{
  (void)args; // Suppress unused parameter warning
  return 0;
}

int shell_ls(char **args)
{
  char searchPath[MAX_PATH];
  if (args[1] != NULL) {
    snprintf(searchPath, sizeof(searchPath), "%s\\*", args[1]);
  } else {
    snprintf(searchPath, sizeof(searchPath), "*");
  }

  WIN32_FIND_DATAA findFileData;
  HANDLE hFind = FindFirstFileA(searchPath, &findFileData);

  if (hFind == INVALID_HANDLE_VALUE) {
    fprintf(stderr, "shell: FindFirstFile failed (%lu)\n", GetLastError());
    return 1;
  }

  do {
    if (strcmp(findFileData.cFileName, ".") == 0 ||
        strcmp(findFileData.cFileName, "..") == 0) {
          continue;
        }
    if (findFileData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
      setConsoleColor(FOREGROUND_BLUE | FOREGROUND_INTENSITY);
      printf("%s/\n", findFileData.cFileName);
    } else {
      setConsoleColor(FOREGROUND_GREEN | FOREGROUND_INTENSITY);
      printf("%s\n", findFileData.cFileName);
    }
  } while (FindNextFileA(hFind, &findFileData) != 0);

  resetConsoleColor();

  FindClose(hFind);

  return 1;
}

int shell_mkdir(char **args)
{
  if (args[1] == NULL) {
    fprintf(stderr, "shell: expected argument to \"mkdir\"\n");
  } else {
    if (!CreateDirectoryA(args[1], NULL)) {
      fprintf(stderr, "shell: CreateDirectory failed (%lu)\n", GetLastError());
    }
  }
  return 1;
}

int shell_rmdir(char **args)
{
  if (args[1] == NULL) {
    fprintf(stderr, "shell: expected argument to \"rmdir\"\n");
  } else {
    if (!RemoveDirectoryA(args[1])) {
      fprintf(stderr, "shell: RemoveDirectory failed (%lu)\n", GetLastError());
    }
  }
  return 1;
}

int shell_clear(char **args)
{
  (void)args; // Suppress unused parameter warning
  printf("\033[2J\033[H"); // ANSI escape codes to clear screen and move cursor to home position
  fflush(stdout);
  return 1;
}

int shell_touch(char **args)
{
  if (args[1] == NULL) {
    fprintf(stderr, "shell: expected argument to \"touch\"\n");
  } else {
    HANDLE hFile = CreateFileA(args[1], GENERIC_WRITE, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hFile == INVALID_HANDLE_VALUE) {
      fprintf(stderr, "shell: CreateFile failed (%lu)\n", GetLastError());
    } else {
      CloseHandle(hFile);
    }
  }
  return 1;
}

/*Shell commands - End*/
/*----------------------------------------------------------------------------------------------*/