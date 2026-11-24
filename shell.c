// Based on https://brennan.io/2015/01/16/write-a-shell-in-c/

#define SHELL_TOK_BUFSIZE 64
#define SHELL_ARG_BUFSIZE 128

// #include "shell.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <windows.h>

static HANDLE hConsole;
static WORD defaultAttributes;

void initConsole() 
{
    hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_SCREEN_BUFFER_INFO consoleInfo;
    GetConsoleScreenBufferInfo(hConsole, &consoleInfo);
    defaultAttributes = consoleInfo.wAttributes;
}

void setConsoleColor(WORD color) 
{
    SetConsoleTextAttribute(hConsole, color);
}

void resetConsoleColor() 
{
    SetConsoleTextAttribute(hConsole, defaultAttributes);
}


int shell_cd(char **args);
int shell_help(char **args);
int shell_exit(char **args);
int shell_ls(char **args);
int shell_mkdir(char **args);
int shell_rmdir(char **args);
int shell_clear(char **args);
int shell_touch(char **args);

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

/*
 * May need to be modified for error handling instead of just exiting the program. 
 */
char *shell_read_line(void)
{
  char *line_buf = NULL;
  size_t line_size = 0;
  ssize_t line_len; 
  line_len = getline(&line_buf, &line_size, stdin);
  if (line_len == -1) {
    if (feof(stdin)) {
      exit(EXIT_SUCCESS);  // EOF found, exit normally
    } else  {
      perror("readline");
      exit(EXIT_FAILURE);
    }
  }
  return line_buf;
}

/* Auxiliary functions - Begin */
/*----------------------------------------------------------------------------------------------*/

static void *xrealloc(void *ptr, size_t new_size) {
  void *new_ptr = realloc(ptr, new_size);
  if (!new_ptr) {
    fprintf(stderr, "shell: allocation error\n");
    free(ptr);  // Free the old pointer to avoid memory leak
    exit(EXIT_FAILURE);
  }
  return new_ptr;
}

static void append_char(char **str, size_t *len, size_t cap, char ch) {
  if (*len + 1 >= cap) { // +1 for the null terminator
    cap *= 2;
    *str = xrealloc(*str, cap);
  }
  (*str)[(*len)++] = ch;
  (*str)[*len] = '\0';  // Null-terminate the string
}

static char *duplicate_string(const char *src) {
  size_t len = strlen(src);
  char *dest = malloc(len + 1);
  if (!dest) {
    fprintf(stderr, "shell: allocation error\n");
    exit(EXIT_FAILURE);
  }
  strcpy(dest, src);
  return dest;
}

static void push_token(char ***tokens, size_t *num_tokens, size_t *cap_tokens, char *token) {
  if (*num_tokens + 1 >= *cap_tokens) { 
    *cap_tokens *= 2;
    *tokens = xrealloc(*tokens, (*cap_tokens) * sizeof(char*));
  }
  (*tokens)[(*num_tokens)++] = token;
  (*tokens)[*num_tokens] = NULL; 
}

/*----------------------------------------------------------------------------------------------*/
/* Auxiliary functions - End */

/*
 * @brief Split a line into tokens (arguments).
 * @param line The input line to split.
 * @return An array of strings (tokens), terminated by a NULL pointer.
 * Note: updated to handle quoted strings and escaped characters. Quoted strings are treated as single tokens, 
 * and escaped characters are included in the token without the backslash.
 */
char **shell_split_line(char *line)
{
  size_t token_array_size = SHELL_TOK_BUFSIZE, token_array_pos = 0;
  char **tokens = malloc(token_array_size * sizeof(char*));
  if (!tokens) {
    fprintf(stderr, "shell: allocation error\n");
    exit(EXIT_FAILURE);
  }
  tokens[0] = NULL; // Initialize the first token to NULL

  size_t temp_buffer_size = SHELL_ARG_BUFSIZE, temp_buffer_pos = 0;
  char *temp_buffer = malloc(temp_buffer_size * sizeof(char));
  if (!temp_buffer) {
    fprintf(stderr, "shell: allocation error\n");
    exit(EXIT_FAILURE);
  }

  temp_buffer[0] = '\0'; // Initialize the temp buffer to an empty string

  char quote_char = 0; // 0 means no quote is currently open
  int in_escape = 0; // Flag to indicate if the next character is escaped

  for (int i = 0; line[i] != '\0'; i++) {
    char c = line[i];

    if (in_escape) {
      append_char(&temp_buffer, &temp_buffer_pos, temp_buffer_size, c);
      in_escape = 0;
    } else if (c == '\\') {
      in_escape = 1;
    } else if (quote_char) {
      if (c == quote_char) {
        quote_char = 0; // Close the quote
      } else {
        append_char(&temp_buffer, &temp_buffer_pos, temp_buffer_size, c);
      }
    } else if (c == '"' || c == '\'') {
      quote_char = c; // Open a new quote
    } else if (c == ' ' || c == '\t' || c == '\n') {
      if (temp_buffer_pos > 0) { // Only push non-empty tokens
        push_token(&tokens, &token_array_pos, &token_array_size, duplicate_string(temp_buffer));
        temp_buffer_pos = 0; // Reset temp buffer position
        temp_buffer[0] = '\0'; // Reset temp buffer to empty string
      }
    } else {
      append_char(&temp_buffer, &temp_buffer_pos, temp_buffer_size, c);
    }
  }

  if (temp_buffer_pos > 0) { // Push the last token if any
    push_token(&tokens, &token_array_pos, &token_array_size, duplicate_string(temp_buffer));
  }

  if (quote_char) {
    fprintf(stderr, "shell: unmatched quote\n");
  }

  free(temp_buffer);

  return tokens;
}

/*
 * @brief Launch a program and wait for it to terminate.
 * @param args The command line arguments (including the program name).
 * @return 1 if the shell should continue running, 0 if it should exit.
 * Note: As Windows does not have a direct equivalent to fork/exec, we use CreateProcessW to launch a new process.
 * The function also sets up pipes to capture the output of the child process.
 */
int shell_launch(char **args)
{

  /*BOOL CreateProcessW(
    LPCWSTR               lpApplicationName,    // Path to executable
    LPWSTR                lpCommandLine,        // Command line arguments
    LPSECURITY_ATTRIBUTES lpProcessAttributes,  // Process security descriptors
    LPSECURITY_ATTRIBUTES lpThreadAttributes,   // Thread security descriptors
    BOOL                  bInheritHandles,      // Can child inherit parent's handles?
    DWORD                 dwCreationFlags,      // Flags (e.g., creation states)
    LPVOID                lpEnvironment,        // Environment variables block
    LPCWSTR               lpCurrentDirectory,   // Working directory for child
    LPSTARTUPINFOW        lpStartupInfo,        // Configuration (window size, stdio handles)
    LPPROCESS_INFORMATION lpProcessInformation  // OUT: Receives handles to new process/thread
);*/

  HANDLE hReadPipe, hWritePipe;
  SECURITY_ATTRIBUTES saAttr;

  // Set Security Attributes to allow handle inheritance
  ZeroMemory(&saAttr, sizeof(saAttr));
  saAttr.nLength = sizeof(SECURITY_ATTRIBUTES);
  saAttr.bInheritHandle = TRUE; // Allow child process to inherit handles
  saAttr.lpSecurityDescriptor = NULL;

  // Create a pipe for the child process's STDOUT.
  if( !CreatePipe(&hReadPipe, &hWritePipe, &saAttr, 0)) {
    fprintf(stderr, "shell: CreatePipe failed (%lu)\n", GetLastError());
    return 1;
  }

  // Ensure the read handle to the pipe is not inherited.
  if( !SetHandleInformation(hReadPipe, HANDLE_FLAG_INHERIT, 0)) {
    fprintf(stderr, "shell: SetHandleInformation failed (%lu)\n", GetLastError());
    CloseHandle(hReadPipe);
    CloseHandle(hWritePipe);
    return 1;
  }

  STARTUPINFOW si;
  PROCESS_INFORMATION pi;

  ZeroMemory(&si, sizeof(si));
  si.cb = sizeof(STARTUPINFOW);
  si.dwFlags = STARTF_USESTDHANDLES;
  si.hStdOutput = hWritePipe; // Redirect STDOUT to the write end of the pipe
  si.hStdError = hWritePipe;  // Redirect STDERR to the write end of the pipe
  si.hStdInput = GetStdHandle(STD_INPUT_HANDLE); // Keep STDIN as is

  ZeroMemory(&pi, sizeof(PROCESS_INFORMATION));

  // CreateProcessW modifies the command line string, so it must be a mutable buffer (WCHAR[])
  WCHAR cmdLine[4096];
  cmdLine[0] = L'\0'; // Initialize to empty string

  // Spawn the child process
  BOOL success = CreateProcessW(
    NULL,           // Application name (NULL means use command line)
    cmdLine,        // Command line arguments
    NULL,           // Process security attributes
    NULL,           // Thread security attributes
    TRUE,           // bInheritHandles = TRUE (crucial for passing pipe handles)
    0,              // Creation flags
    NULL,           // Environment block
    NULL,           // Current directory (NULL = inherit parent's)
    &si,            // Startup info struct
    &pi             // Process information struct
  );

  if (!success) {
    fprintf(stderr, "CreateProcessW failed (%lu)\n", GetLastError());
    CloseHandle(hReadPipe);
    CloseHandle(hWritePipe);
    return 1;
  }

  CloseHandle(hWritePipe); // Close the write end of the pipe in the parent process

  char buffer[4096];
  DWORD bytesRead;

  printf("\n--- Output from Child Process ---\n");
  while (ReadFile(hReadPipe, buffer, sizeof(buffer) - 1, &bytesRead, NULL) && bytesRead > 0) {
    buffer[bytesRead] = '\0'; // Null-terminate the string
    printf("%s", buffer);
  }
  printf("---------------------------------\n");

  WaitForSingleObject(pi.hProcess, INFINITE);

  DWORD exitCode = 0;
  GetExitCodeProcess(pi.hProcess, &exitCode);
  printf("Child process exited with code: %lu\n", exitCode);

  CloseHandle(pi.hProcess);
  CloseHandle(pi.hThread);
  CloseHandle(hReadPipe);

  return 1;
}

int shell_execute(char **args)
{
  int i;
  if (args[0] == NULL) {
    // An empty command was entered.
    return 1;
  }
  for (i = 0; i < shell_num_builtins(); i++) {
    if (strcmp(args[0], builtin_str[i]) == 0) {
      return (*builtin_func[i])(args);
    }
  }

  return shell_launch(args);
}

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
