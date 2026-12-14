#ifndef __CONIO2_H
#define __CONIO2_H

#include <cstdio>
#include <unistd.h>
#include <fcntl.h>
#include <termios.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>


#define FOREGROUND_BLACK        	30
#define FOREGROUND_BLUE         	34
#define FOREGROUND_GREEN        	32
#define FOREGROUND_CYAN         	36
#define FOREGROUND_RED          	31
#define FOREGROUND_MAGENTA      	35
#define FOREGROUND_LIGHTBLACK   	90
#define FOREGOUND_LIGHTBLUE    		94
#define FOREGROUND_LIGHTGREEN   	92
#define FOREGROUND_LIGHTCYAN    	96
#define FOREGROUND_LIGHTRED     	91
#define FOREGRPOUND_LIGHTMAGENTA	95
#define FOREGROUND_YELLOW       	33
#define FOREGROUND_WHITE        	37
#define FOREGROUND_DEFAULT			39
#define FOREGROUND_RESET			0

#define BACKGROUND_BLACK        	40
#define BACKGROUND_BLUE         	44
#define BACKGROUND_GREEN        	42
#define BACKGROUND_CYAN         	46
#define BACKGROUND_RED          	41
#define BACKGROUND_MAGENTA      	45
#define BACKGROUND_LIGHTBLACK   	100
#define BACKGOUND_LIGHTBLUE    		104
#define BACKGROUND_LIGHTGREEN   	102
#define BACKGROUND_LIGHTCYAN    	106
#define BACKGROUND_LIGHTRED     	101
#define BACKGRPOUND_LIGHTMAGENTA	105
#define BACKGROUND_YELLOW       	43
#define BACKGROUND_WHITE        	47
#define BACKGROUND_DEFAULT			49
#define BACKGROUND_RESET			0

typedef struct{
	int x;
	int y;	
} COORD;

#ifdef __cplusplus
extern "C" {
#endif

void setCursorType(int height, int visible);
void gotoxy(int x, int y);
void textcolor(int color);
void textbackground(int color);
int wherex();
int wherey();
COORD wherexy();
void delline();
void clreol();
void clrscr();
int getch();
int getch2();
bool kbhit();
int kbhit2();

#ifdef __cplusplus
}
#endif

#endif

