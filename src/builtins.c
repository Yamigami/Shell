#include "builtins.h"
#include "console.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

// Shell Commands for Managing Files & Directories
static int shell_cd(char **args);
static int shell_help(char **args);
static int shell_exit(char **args);
static int shell_ls(char **args);
static int shell_mkdir(char **args);
static int shell_rmdir(char **args);
static int shell_clear(char **args);
static int shell_touch(char **args);
static int shell_cp(char **args);
static int shell_mv(char **args);
static int shell_rm(char **args);

// Text Processing Commands
static int shell_cat(char **args);
static int shell_grep(char **args);
static int shell_sort(char **args);

const char *builtin_str[] = {
  "cd",
  "help",
  "exit",
  "ls",
  "mkdir",
  "rmdir",
  "clear",
  "touch",
  "cp",
  "mv",
  "rm",
  "cat",
  "grep",
  "sort"
};

int (*builtin_func[]) (char **) = {
  &shell_cd,
  &shell_help,
  &shell_exit,
  &shell_ls,
  &shell_mkdir,
  &shell_rmdir,
  &shell_clear,
  &shell_touch,
  &shell_cp,
  &shell_mv,
  &shell_rm,
  &shell_cat,
  &shell_grep,
  &shell_sort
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
    return 1;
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
    return 1;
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
    return 1;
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

int shell_cp(char **args)
{
  if (args[1] == NULL || args[2] == NULL) {
    fprintf(stderr, "shell: expected arguments to \"cp\"\n");
    return 1;
  } else {
    if (!CopyFileA(args[1], args[2], FALSE)) {
      fprintf(stderr, "shell: CopyFile failed (%lu)\n", GetLastError());
    }
  }
  return 1;
}

int shell_mv(char **args)
{
  if (args[1] == NULL || args[2] == NULL) {
    fprintf(stderr, "shell: expected arguments to \"mv\"\n");
    return 1;
  } 
  
  char dest[MAX_PATH];
  DWORD attributes = GetFileAttributesA(args[2]);
  if (attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY)) {
    const char *filename = strrchr(args[1], '\\');
    const char *fwdslash = strrchr(args[1], '/');
    if (filename == NULL || (fwdslash != NULL && fwdslash > filename)) {
      filename = fwdslash;
    }
    filename = (filename != NULL) ? filename + 1 : args[1];
    snprintf(dest, sizeof(dest), "%s\\%s", args[2], filename);
  }
  else{
    snprintf(dest, sizeof(dest), "%s", args[2]);
  }

  if (!MoveFileA(args[1], dest)) {
    fprintf(stderr, "shell: MoveFile failed (%lu)\n", GetLastError());
  }
  
  return 1;
}

int shell_rm(char **args)
{
  if (args[1] == NULL) {
    fprintf(stderr, "shell: expected argument to \"rm\"\n");
    return 1;
  } else {
    if (!DeleteFileA(args[1])) {
      fprintf(stderr, "shell: DeleteFile failed (%lu)\n", GetLastError());
    }
  }
  return 1;
}

int shell_cat(char **args)
{
  if (args[1] == NULL) {
    fprintf(stderr, "shell: expected argument to \"cat\"\n");
    return 1;
  } else {
    FILE *file = fopen(args[1], "r");
    if (file == NULL) {
      fprintf(stderr, "shell: fopen failed (%s)\n", args[1]);
      return 1;
    }

    char buffer[1024];
    size_t bytesRead;
    while ((bytesRead = fread(buffer, 1, sizeof(buffer), file)) > 0) {
      fwrite(buffer, 1, bytesRead, stdout);
    }

    fclose(file);
    printf("\n");
  }
  return 1;
}

int shell_grep(char **args)
{
  if (args[1] == NULL || args[2] == NULL) {
    fprintf(stderr, "shell: expected 2 arguments to \"grep\"\n");
    return 1;
  } else {
    FILE *file = fopen(args[2], "r");
    if (file == NULL) {
      fprintf(stderr, "shell: fopen failed (%s)\n", args[2]);
      return 1;
    }

    char buffer[1024];
    int line_number = 1;
    
    while (fgets(buffer, sizeof(buffer), file) != NULL) {
      if (strstr(buffer, args[1]) != NULL) {
        setConsoleColor(FOREGROUND_GREEN | FOREGROUND_INTENSITY);
        printf("%d: ", line_number);
        resetConsoleColor();
        printWordHighlightedinRed(buffer, args[1]);
      }
      line_number++;
    }

    fclose(file);
  }
  printf("\n");
  return 1;
}

static int cmp_str (const void *a, const void *b) {
  const char *str_a = *(const char **)a;
  const char *str_b = *(const char **)b;
  return _stricmp(str_a, str_b);
}

static void free_lines(char **lines, size_t count) {
  for (size_t i = 0; i < count; i++) {
    free(lines[i]);
  }
  free(lines);
}

int shell_sort(char **args)
{
  if (args[1] == NULL) {
    fprintf(stderr, "shell: expected argument to \"sort\"\n");
    return 1;
  } else {
    FILE *file = fopen(args[1], "r");
    if (file == NULL) {
      fprintf(stderr, "shell: fopen failed (%s)\n", args[1]);
      return 1;
    }

    char **lines = NULL;
    size_t count = 0;
    size_t capacity = 0;

    char *line = NULL;
    size_t len = 0;
    ssize_t nread;

    while ((nread = getline(&line, &len, file)) != -1) {
      if (count >= capacity) {
        size_t new_capacity = (capacity == 0) ? 10 : capacity * 2;
        char **tmp = realloc(lines, new_capacity * sizeof(char*));
        if (tmp == NULL) {
          fprintf(stderr, "shell: memory allocation failed\n");
          free(line);
          free_lines(lines, count);
          fclose(file);
          return 1;
        }
        lines = tmp;
        capacity = new_capacity;
      }

      if (nread > 0 && line[nread-1] == '\n'){
        line[nread-1] = '\0';
      }

      lines[count] = strdup(line);
      if (lines[count] == NULL){
        fprintf(stderr, "shell: strdup failed\n");
        free(line);
        free_lines(lines, count);
        fclose(file);
        return 1;
      } 
      count++;
    }

    free(line);
    fclose(file);

    qsort(lines, count, sizeof(char*), cmp_str);

    for (size_t i = 0; i < count; i++) {
      printf("%s\n", lines[i]);
    }
    free_lines(lines, count);

    printf("\n");
  }
  return 1;
}
/*Shell commands - End*/
/*----------------------------------------------------------------------------------------------*/