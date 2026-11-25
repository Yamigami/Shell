#include <stdio.h>
#include <windows.h>
#include <string.h>

#include "builtins.h"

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
  // si.dwFlags = STARTF_USESTDHANDLES;
  si.dwFlags = 0; // Gave up on piping for the time being
  si.hStdOutput = hWritePipe; // Redirect STDOUT to the write end of the pipe
  si.hStdError = hWritePipe;  // Redirect STDERR to the write end of the pipe
  si.hStdInput = GetStdHandle(STD_INPUT_HANDLE); // Keep STDIN as is

  ZeroMemory(&pi, sizeof(PROCESS_INFORMATION));

  // CreateProcessW modifies the command line string, so it must be a mutable buffer (WCHAR[])
  // Build the command line string from args

  // 1. Join args[] into a single string
  char narrowCmd[4096] = {0};
  size_t offset = 0;

  for (int i = 0; args[i] != NULL; i++) {
    int hasSpace = (strchr(args[i], ' ') != NULL);
    int written = snprintf(
      narrowCmd + offset,
      sizeof(narrowCmd) - offset,
      "%s%s%s%s",
      (i > 0) ? " " : "",       // Add space between arguments
      hasSpace ? "\"" : "",     // Quote if argument contains spaces
      args[i],
      hasSpace ? "\"" : ""
    );

    if (written < 0 || (size_t)written >= sizeof(narrowCmd) - offset) {
      fprintf(stderr, "shell: command line too long\n");
      CloseHandle(hReadPipe);
      CloseHandle(hWritePipe);
      return 1;
    }
    offset += written;
  }

  // 2. Convert the narrow string to WCHAR for CreateProcessW
  WCHAR cmdLine[4096];
  if (MultiByteToWideChar(CP_UTF8, 0, narrowCmd, -1, cmdLine, 4096) == 0) {
    fprintf(stderr, "shell: failed to convert command line (%lu)\n", GetLastError());
    CloseHandle(hReadPipe);
    CloseHandle(hWritePipe);
    return 1;
  }

  // Spawn the child process
  BOOL success = CreateProcessW(
    NULL,           // Application name (NULL means use command line)
    cmdLine,        // Command line arguments
    NULL,           // Process security attributes
    NULL,           // Thread security attributes
    FALSE,          // gave up on piping for the time being
    // TRUE,           // bInheritHandles = TRUE (crucial for passing pipe handles)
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

  while (ReadFile(hReadPipe, buffer, sizeof(buffer) - 1, &bytesRead, NULL) && bytesRead > 0) {
    buffer[bytesRead] = '\0'; 
    printf("%s", buffer);
  }

  WaitForSingleObject(pi.hProcess, INFINITE);

  DWORD exitCode = 0;
  GetExitCodeProcess(pi.hProcess, &exitCode);

  CloseHandle(pi.hProcess);
  CloseHandle(pi.hThread);
  CloseHandle(hReadPipe);

  return 1;
}

int shell_execute(char **args)
{
  if (args[0] == NULL) {
    // An empty command was entered.
    return 1;
  }
  int builtin_status = shell_run_builtin(args);
  if (builtin_status != -1) {
    return builtin_status; // Return the status from the built-in command
  }

  return shell_launch(args);
}

