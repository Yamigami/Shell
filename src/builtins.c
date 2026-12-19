#define _WIN32_WINNT 0x0501

#define TOP_MAX_PROCS 1024
#include "builtins.h"
#include "console.h"
#include "utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <ctype.h>
#include <stddef.h>
#include <psapi.h>
#include <tlhelp32.h>
#include <conio.h>
#include <stdbool.h>
#include <basetsd.h>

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
static int shell_head(char **args);
static int shell_tail(char **args);
static int shell_wc(char **args);

// System Monitoring and Process Management Commands
static int shell_top(char **args);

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
  "sort",
  "head",
  "tail",
  "wc",
  "top"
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
  &shell_sort,
  &shell_head,
  &shell_tail,
  &shell_wc,
  &shell_top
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
static int shell_cd(char **args)
{
  if (args[1] == NULL) {
    fprintf(stderr, "shell: expected argument to \"cd\"\n");
  } else {
    if (!SetCurrentDirectoryA(args[1])) {
      fprintf(stderr, "Destination folder not found!\n");
    }
  }
  return 1;
}

static int shell_help(char **args)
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

static int shell_exit(char **args)
{
  (void)args; // Suppress unused parameter warning
  return 0;
}

static int shell_ls(char **args)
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

static int shell_mkdir(char **args)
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

static int shell_rmdir(char **args)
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

static int shell_clear(char **args)
{
  (void)args; // Suppress unused parameter warning
  printf("\033[2J\033[H"); // ANSI escape codes to clear screen and move cursor to home position
  fflush(stdout);
  return 1;
}

static int shell_touch(char **args)
{
  if (args[1] == NULL) {
    fprintf(stderr, "shell: expected argument to \"touch\"\n");
    return 1;
  }

  HANDLE hFile = CreateFileA(args[1], 
                             FILE_WRITE_ATTRIBUTES,
                             FILE_SHARE_READ | FILE_SHARE_WRITE,
                             NULL, 
                             OPEN_ALWAYS, 
                             FILE_ATTRIBUTE_NORMAL, 
                             NULL);

    if (hFile == INVALID_HANDLE_VALUE) {
      fprintf(stderr, "shell: CreateFile failed (%lu)\n", GetLastError());
      return 1;
    } 

    FILETIME ft;
    SYSTEMTIME st;
    GetSystemTime(&st);
    SystemTimeToFileTime(&st, &ft);

    if (!SetFileTime(hFile, NULL, &ft, &ft)) {
      fprintf(stderr, "shell: SetFileTime failed (%lu)\n", GetLastError());
    }

  CloseHandle(hFile);

    return 1;
}


static int shell_cp(char **args)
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

static int shell_mv(char **args)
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

static int shell_rm(char **args)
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

static int shell_cat(char **args)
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

static int shell_grep(char **args)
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
      // Only increment if the chunk ended with a newline
      if (strchr(buffer, '\n') != NULL) {
        line_number++;
      }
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

static int shell_sort(char **args)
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
    SSIZE_T nread;

    while ((nread = portable_getline(&line, &len, file)) != -1) {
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

static int shell_head (char **args)
{
  if (args[1] == NULL){
    fprintf(stderr, "shell: expected argument to head \"head\"\n");
    return 1;
  }
  
  FILE *file = fopen(args[1], "rb");
  if (file == NULL){
    fprintf(stderr, "shell: fopen failed (%s)\n", args[1]);
    return 1;
  }
  
  char buffer[1024];
  size_t bytesRead;
  
  int lines = 0;
  int nlines_display = 10; //may be used for additional parameters

  while (lines < nlines_display && (bytesRead = fread(buffer, 1, sizeof(buffer), file)) > 0) {
    size_t bytestoWrite = bytesRead;

    for (size_t i = 0; i < bytesRead; i++){
      if (buffer[i] == '\n'){
        lines ++;
        if (lines == nlines_display){
          bytestoWrite = i+1;
          break;
        }
      }
    }
    
    fwrite(buffer, 1, bytestoWrite, stdout);
  }

  fclose(file);
  printf("\n");

  return 1;
}

static int shell_tail (char **args)
{
  if (args[1] == NULL){
    fprintf(stderr, "shell: expected argument to \"tail\"\n");
    return 1;
  }

  FILE *file = fopen(args[1], "rb");
  if (file == NULL){
    fprintf(stderr, "shell: fopen failed (%s)\n", args[1]);
    return 1;
  }

  // get file size
  if (fseek(file, 0L, SEEK_END) != 0){
    fprintf(stderr, "shell: fseek failed (%s)\n", args[1]);
    fclose(file);
    return 1;
  }
  long fileSize = ftell(file);
  long pos = fileSize;
  bool firstChunk = true;

  char buffer[1024];
  int lines = 0;
  int nlines_display = 10;

  while(pos > 0 && lines < nlines_display){
    long readSize = (pos >= (long)sizeof(buffer)) ? (long)sizeof(buffer) : pos;
    pos -= readSize;

    fseek(file, pos, SEEK_SET);
    size_t bytesRead = fread(buffer, 1, readSize, file);

    long startIndex = (long)bytesRead - 1;

    // if text does not end with \n -> just adding 1 to nlines_display fails
    if (firstChunk && bytesRead > 0 && buffer[startIndex] == '\n'){
      startIndex--;
    }

    firstChunk = false;

    for (long i = (long)bytesRead; i >= 0; i--){
      if (buffer[i] == '\n'){
        lines++;
        if (lines == nlines_display){
          pos = pos + i + 1;
          break;
        }
      }
    }
  }

  fseek(file, pos, SEEK_SET);
  size_t bytesRead;

  while((bytesRead = fread(buffer, 1, sizeof(buffer), file)) > 0){
    fwrite(buffer, 1, bytesRead, stdout);
  }

  fclose(file);
  printf("\n");

  return 1;
}

/* Note: Works differently from wc 
 * as defined by POSIX, a line needs '\n'
*/
static int shell_wc (char **args)
{
  if (args[1] == NULL){
    fprintf(stderr, "shell: expected argument to \"wc\"\n");
    return 1;
  }

  FILE *file = fopen(args[1], "rb");
  if (file == NULL){
    fprintf(stderr, "shell: fopen failed (%s)\n", args[1]);
    return 1;
  }

  size_t nlines = 0, nwords = 0, nbytes = 0;
  size_t nread;
  unsigned char last_char = '\n';

  unsigned char buffer[1024];
  bool in_word = false;
  
  while((nread = fread(buffer, 1, sizeof(buffer), file)) > 0){
    nbytes += nread;

    for (size_t i = 0; i < nread; i++){
      if (buffer[i] == '\n'){
        nlines++;
      }
      last_char = buffer[i];

      if (isspace(buffer[i])){
        in_word = false;
      } else if (!in_word){
        in_word = true;
        nwords++;
      }
    }
  }
  if (last_char != '\n'){
    nlines++;
  }

  if (ferror(file)){
    fprintf(stderr, "shell: fread failed (%s)\n", args[1]);
    fclose(file);
    return 1;
  }

  fclose(file);
  printf("%zu %zu %zu %s\n", nlines, nwords, nbytes, args[1]);

  return 1;
}

typedef struct {
  DWORD pid;
  char name[MAX_PATH];
  size_t memKB;
  double cpuPercent;
  int accessible;
} ProcInfo;

typedef struct {
  DWORD pid;
  ULONGLONG createTime;
  ULONGLONG totalProcTime;
} CPUSample;

typedef enum {
  SORT_BY_MEM,
  SORT_BY_CPU
} TopSortMode;

typedef struct {
  ProcInfo list[TOP_MAX_PROCS];
  int count;

  CPUSample prev_samples[TOP_MAX_PROCS];
  int prev_count;
  ULONGLONG prev_sys_time;

  int scroll_offset;
  TopSortMode sort_mode;
} TopState;

/* Helper functions for top - begin*/
/*----------------------------------------------------------------------------------------------*/
static int cmp_mem_desc(const void *a, const void *b)
{
  const ProcInfo *pa = (const ProcInfo*)a;
  const ProcInfo *pb = (const ProcInfo*)b;

  if(pa->accessible != pb->accessible){
    return (pb->accessible - pa->accessible);
  }
  if(pb->memKB > pa->memKB){
    return 1;
  }
  if(pb->memKB < pa->memKB){
    return -1;
  }
  return 0;
}

static int cmp_cpu_desc(const void *a, const void *b)
{
  const ProcInfo *pa = (const ProcInfo *)a;
  const ProcInfo *pb = (const ProcInfo *)b;

  if (pa->accessible != pb->accessible) {
    return pb->accessible - pa->accessible;
  }
  if (pb->cpuPercent > pa->cpuPercent) return 1;
  if (pb->cpuPercent < pa->cpuPercent) return -1;
  return cmp_mem_desc(a, b); // Tie-breaker by memory
}

static int getTerminalRows(void)
{
  CONSOLE_SCREEN_BUFFER_INFO csbi;
  if (GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &csbi)) {
    return csbi.srWindow.Bottom - csbi.srWindow.Top + 1;
  }
  return 25;
}

// Helper to convert FILETIME to a 64-bit integer (100-nanosecond intervals)
static ULONGLONG filetime_to_ull(const FILETIME *ft) 
{
  return (((ULONGLONG)ft->dwHighDateTime) << 32) | ft->dwLowDateTime;
}

static void sort_processes(TopState *state)
{
  if (state->sort_mode == SORT_BY_CPU) {
    qsort(state->list, state->count, sizeof(ProcInfo), cmp_cpu_desc);
  } else {
    qsort(state->list, state->count, sizeof(ProcInfo), cmp_mem_desc);
  }
}

static void collect_processes(TopState *state)
{
  FILETIME ftIdle, ftKernel, ftUser;
  GetSystemTimes(&ftIdle, &ftKernel, &ftUser);
  ULONGLONG currSysTime = filetime_to_ull(&ftKernel) + filetime_to_ull(&ftUser);
  ULONGLONG sysDelta = (state->prev_sys_time > 0 && currSysTime > state->prev_sys_time)
                       ? (currSysTime - state->prev_sys_time) : 0;

  CPUSample currSamples[TOP_MAX_PROCS];
  int currCount = 0;
  state->count = 0;

  HANDLE hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
  if (hSnap == INVALID_HANDLE_VALUE) {
    return;
  }

  PROCESSENTRY32 pe;
  pe.dwSize = sizeof(PROCESSENTRY32);

  if (Process32First(hSnap, &pe)) {
    do {
      if (state->count >= TOP_MAX_PROCS) break;

      ProcInfo *p = &state->list[state->count];
      p->pid = pe.th32ProcessID;
      strncpy(p->name, pe.szExeFile, MAX_PATH - 1);
      p->name[MAX_PATH - 1] = '\0';
      p->memKB = 0;
      p->cpuPercent = 0.0;
      p->accessible = 0;

      HANDLE hProc = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pe.th32ProcessID);
      if (hProc) {
        PROCESS_MEMORY_COUNTERS pmc = {0};
        pmc.cb = sizeof(pmc);
        if (GetProcessMemoryInfo(hProc, &pmc, sizeof(pmc))) {
          p->memKB = pmc.WorkingSetSize / 1024;
          p->accessible = 1;

          FILETIME ftCreate, ftExit, ftProcKernel, ftProcUser;
          if (GetProcessTimes(hProc, &ftCreate, &ftExit, &ftProcKernel, &ftProcUser)) {
            ULONGLONG cTime = filetime_to_ull(&ftCreate);
            ULONGLONG pTime = filetime_to_ull(&ftProcKernel) + filetime_to_ull(&ftProcUser);

            if (sysDelta > 0) {
              for (int j = 0; j < state->prev_count; j++) {
                if (state->prev_samples[j].pid == pe.th32ProcessID &&
                    state->prev_samples[j].createTime == cTime) {
                  ULONGLONG procDelta = (pTime > state->prev_samples[j].totalProcTime)
                                        ? (pTime - state->prev_samples[j].totalProcTime) : 0;
                  p->cpuPercent = (100.0 * procDelta) / sysDelta;
                  break;
                }
              }
            }

            if (currCount < TOP_MAX_PROCS) {
              currSamples[currCount++] = (CPUSample){ pe.th32ProcessID, cTime, pTime };
            }
          }
        }
        CloseHandle(hProc);
      }
      state->count++;
    } while (Process32Next(hSnap, &pe));
  }
  CloseHandle(hSnap);

  memcpy(state->prev_samples, currSamples, currCount * sizeof(CPUSample));
  state->prev_count = currCount;
  state->prev_sys_time = currSysTime;

  sort_processes(state);
}

static void render_frame(TopState *state)
{
  int term_rows = getTerminalRows();
  int visible_rows = term_rows > 6 ? term_rows - 4 : 5;

  int max_scroll = state->count > visible_rows ? state->count - visible_rows : 0;
  if (state->scroll_offset > max_scroll) state->scroll_offset = max_scroll;
  if (state->scroll_offset < 0) state->scroll_offset = 0;

  int start = state->scroll_offset;
  int end = start + visible_rows;
  if (end > state->count) end = state->count;

  char frame[65536];
  int offset = 0;

  const char *mem_hdr = (state->sort_mode == SORT_BY_MEM) ? "MEMORY (MB)*" : "MEMORY (MB)";
  const char *cpu_hdr = (state->sort_mode == SORT_BY_CPU) ? "CPU (%)*" : "CPU (%)";

  // \033[H moves cursor to (1,1) WITHOUT clearing the screen first
  // \033[K clears leftover characters to the right of each line
  // \033[1;36m 1 -> bold, 36 -> cyan
  // \033[0m resets color
  offset += snprintf(frame + offset, sizeof(frame) - offset,
    "\033[H"
    "\033[1;36m%-8s %-32s %-12s %8s\033[0m\033[K\n"
    "---------------------------------------------------------------\033[K\n",
    "PID", "PROCESS NAME", mem_hdr, cpu_hdr);

  for (int i = start; i < end; i++) {
    ProcInfo *p = &state->list[i];
    if (p->accessible) {
      offset += snprintf(frame + offset, sizeof(frame) - offset,
        "%-8lu %-32.32s %9.2f MB %7.1f%%\033[K\n",
        p->pid, p->name, p->memKB / 1024.0, p->cpuPercent);
    } else { //unaccessible or privileged tasks
      offset += snprintf(frame + offset, sizeof(frame) - offset,
        "\033[90m%-8lu %-32.32s %12s %8s\033[0m\033[K\n",
        p->pid, p->name, "N/A", "N/A");
    }
  }

  offset += snprintf(frame + offset, sizeof(frame) - offset,
    "\033[K\n\033[33mRows %d-%d of %d | [Up/Dn/j/k] Scroll  [PgUp/PgDn] Page  [c/m] Sort  [q] Quit\033[0m\033[K\033[J",
    state->count > 0 ? start + 1 : 0, end, state->count);

  fwrite(frame, 1, offset, stdout);
  fflush(stdout);
}

// Polls input for ~1 second; returns 1 if data should refresh, 0 if only re-render is needed
static int handle_input(TopState *state, int *running)
{
  for (int i = 0; i < 20; i++) {
    if (_kbhit()) {
      int ch = _getch();
      if (ch == 'q' || ch == 'Q') {
        *running = 0;
        return 0;
      } else if (ch == 224 || ch == 0) {
        int ext = _getch();
        int page = getTerminalRows() - 4;
        if (ext == 72) state->scroll_offset--;            // Up Arrow
        else if (ext == 80) state->scroll_offset++;       // Down Arrow
        else if (ext == 73) state->scroll_offset -= page; // Page Up
        else if (ext == 81) state->scroll_offset += page; // Page Down
        return 0; // Re-render immediately without overwriting CPU samples
      } else if (ch == 'k' || ch == 'K') {
        state->scroll_offset--;
        return 0;
      } else if (ch == 'j' || ch == 'J') {
        state->scroll_offset++;
        return 0;
      } else if (ch == 'c' || ch == 'C') {
        state->sort_mode = SORT_BY_CPU;
        sort_processes(state);
        return 0;
      } else if (ch == 'm' || ch == 'M') {
        state->sort_mode = SORT_BY_MEM;
        sort_processes(state);
        return 0;
      }
    }
    Sleep(50);
  }
  return 1; // Timeout elapsed -> refresh process data
}

/*----------------------------------------------------------------------------------------------*/
/* Helper functions for top - end*/

static int shell_top(char **args)
{
  if (args[1] != NULL) {
    fprintf(stderr, "top: options not implemented\n");
    return 1;
  }

  TopState *state = calloc(1, sizeof(TopState));
  if (!state) {
    fprintf(stderr, "top: memory allocation failed\n");
    return 1;
  }

  // Enable ANSI escape codes in case running inside standard Windows Console (conhost)
  HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
  DWORD dwMode = 0;
  if (GetConsoleMode(hOut, &dwMode)) {
    SetConsoleMode(hOut, dwMode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
  }

  printf("\033[?1049h\033[?25l"); // Enter alt buffer & hide cursor

  int running = 1;
  int need_refresh = 1;

  while (running) {
    if (need_refresh) {
      collect_processes(state);
    }
    render_frame(state);
    need_refresh = handle_input(state, &running);
  }

  printf("\033[?25h\033[?1049l"); // Restore screen & cursor
  fflush(stdout);
  free(state);

  return 1;
}

/*Shell commands - End*/
/*----------------------------------------------------------------------------------------------*/