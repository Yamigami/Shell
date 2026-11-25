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