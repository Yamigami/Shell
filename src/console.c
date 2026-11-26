#include <windows.h>
#include <stdio.h>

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

void printWordHighlightedinRed(const char *line, const char *word) 
{
    size_t wordLength = strlen(word);
    const char *cursor = line;
    const char *match;

    while ((match = strstr(cursor, word)) != NULL) 
    {
        // Print text before the match
        printf("%.*s", (int)(match - cursor), cursor);
        
        // Set color and print the matched word
        setConsoleColor(FOREGROUND_RED | FOREGROUND_INTENSITY);
        printf("%.*s", (int)wordLength, match);
        
        // Reset color and move cursor past the matched word
        resetConsoleColor();
        cursor = match + wordLength;
    }
    
    printf("%s", cursor); // Print any remaining text after the last match
}