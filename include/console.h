#ifndef CONSOLE_H
#define CONSOLE_H

#include <windows.h>

void initConsole(void);
void setConsoleColor(WORD color);
void resetConsoleColor(void);
void printWordHighlightedinRed(const char *line, const char *word);

#endif // CONSOLE_H