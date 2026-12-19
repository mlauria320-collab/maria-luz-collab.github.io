#include "conio2.h"
#include <iostream>
#include <cstdio>

static struct termios oldt, newt;

static void set_conio_terminal_mode();
static void reset_terminal_mode();
static int canonicModeOn = 0;

// static struct termios orig_termios;

static void set_conio_terminal_mode()
{
	tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;
    newt.c_lflag &= ~(ICANON | ECHO); // sin canon, sin eco
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);

    canonicModeOn = 1;
}

static void reset_terminal_mode()
{
	tcsetattr(STDIN_FILENO, TCSANOW, &oldt);

    canonicModeOn = 0;
}

bool kbhit()
{
	bool ret;

	set_conio_terminal_mode();
    struct timeval tv = { 0L, 0L };
    fd_set fds;
    FD_ZERO(&fds);
    FD_SET(STDIN_FILENO, &fds);
    ret = select(STDIN_FILENO+1, &fds, NULL, NULL, &tv) > 0;
	reset_terminal_mode();
    return ret;
}

int getch() {
    set_conio_terminal_mode();
    int ch = getchar();
    reset_terminal_mode();
    return ch;
}

int getch2() {
    set_conio_terminal_mode();
    unsigned char ch;
    int chRet = 0;

    if (read(STDIN_FILENO, &ch, 1) != 1) {
        reset_terminal_mode();
        return -1;
    }

    chRet = ch;

    if (ch == 27) { // ESC
        unsigned char seq[4] = {0};
        // leer hasta 3 bytes más con timeout corto
        struct timeval tv = {0, 100000}; // 100 ms
        fd_set fds;
        FD_ZERO(&fds);
        FD_SET(STDIN_FILENO, &fds);

        int n = 0;
        while (n < 3 && select(STDIN_FILENO+1, &fds, NULL, NULL, &tv) > 0) {
            if (read(STDIN_FILENO, &seq[n], 1) == 1) 
                n++;
            FD_ZERO(&fds);
            FD_SET(STDIN_FILENO, &fds);
        }

        // interpretar secuencia
        if (seq[0]=='O' || seq[0]=='[') {
            chRet = 1000 + seq[1] + ch;
            if(seq[1]=='1' || seq[1]=='2')
                chRet += seq[2];
        }
    }

    reset_terminal_mode();
    return chRet;
}

int kbhit2()
{
    unsigned char ch;
    int chRet = 0;

	set_conio_terminal_mode();
    
    struct timeval tv;
    fd_set fds;
    
    tv.tv_sec = 0;
    tv.tv_usec = 0;

    FD_ZERO(&fds);
    FD_SET(STDIN_FILENO, &fds);

    if (select(STDIN_FILENO + 1, &fds, NULL, NULL, &tv) <= 0)
        goto outKbhit2;

    if (read(STDIN_FILENO, &ch, 1) != 1)
        goto outKbhit2;

    chRet = ch;

    if (ch == 27) { // ESC
        unsigned char seq[4] = {0};
        // leer hasta 3 bytes más con timeout corto
        struct timeval tv = {0, 100000}; // 100 ms
        fd_set fds;
        FD_ZERO(&fds);
        FD_SET(STDIN_FILENO, &fds);

        int n = 0;
        while (n < 3 && select(STDIN_FILENO+1, &fds, NULL, NULL, &tv) > 0) {
            if (read(STDIN_FILENO, &seq[n], 1) == 1) 
                n++;
            FD_ZERO(&fds);
            FD_SET(STDIN_FILENO, &fds);
        }

        // interpretar secuencia
        if (seq[0]=='O' || seq[0]=='[') {
            chRet = 1000 + seq[1] + ch;
            if(seq[1]=='1' || seq[1]=='2')
                chRet += seq[2];
        }
    }

    
    // chRet = ch;

    // if (ch == 27)
    // {
    //     tv.tv_sec = 0;
    //     tv.tv_usec = 100000;   // 100 ms

    //     FD_ZERO(&fds);
    //     FD_SET(STDIN_FILENO, &fds);

    //     if (select(STDIN_FILENO + 1, &fds, NULL, NULL, &tv) > 0){
    //         unsigned char ch1;

    //         if (read(STDIN_FILENO, &ch1, 1) == 1){
    //             if (ch1 == '[' || ch1 == 'O'){
    //                 tv.tv_sec = 0;
    //                 tv.tv_usec = 100000;

    //                 FD_ZERO(&fds);
    //                 FD_SET(STDIN_FILENO, &fds);

    //                 if (select(STDIN_FILENO + 1, &fds, NULL, NULL, &tv) > 0){
    //                     unsigned char ch2;

    //                     if (read(STDIN_FILENO, &ch2, 1) == 1){
    //                         chRet = 1000 + ch2;
    //                     }
    //                 }
    //             }
    //         }
    //     }
    // }
    outKbhit2:
    reset_terminal_mode();
    return chRet;
}


char getche()
{
	struct termios oldt, newt;
	int ch;

	tcgetattr(STDIN_FILENO, &oldt );
	newt = oldt;
	newt.c_lflag &= ~ICANON;
    newt.c_lflag &=  ECHO;
	tcsetattr( STDIN_FILENO, TCSANOW, &newt );
	ch = getchar();
	tcsetattr( STDIN_FILENO, TCSANOW, &oldt );
    atexit(reset_terminal_mode);
	return ch;
}

   
void clreol(){
	// printf("\x1B[0K");
    std::cout << "\x1B[0K";
    fflush(stdout);    	

}
      
void delline(){
	// printf("\x1B[2K");
	std::cout << "\x1B[2K";
    fflush(stdout);    	

}

void gotoxy(int x,int y){
	// printf("\x1b[%d;%df",y,x);
	std::cout << "\x1b[" << y << ";" << x << "f";
    fflush(stdout);    	
}
  
void clrscr(){
    // printf("\x1B[H\x1B[J");
    std::cout << "\x1B[H\x1B[J";
    fflush(stdout);    	
    // system("clear");
	gotoxy(1, 1);
}
  
void textbackground(int color){
	// printf("\x1b[1;%dm", color);
	std::cout << "\x1b[1;" << color << "m";
    fflush(stdout);    	
}


void textcolor(int color){
	// printf("\x1b[1;%dm", color);
	std::cout << "\x1b[1;" << color << "m";
    fflush(stdout);    	
}

COORD wherexy(void) {
    COORD pos;
    pos.x = -1;
    pos.y = -1;

   	struct termios oldt, newt;

    // Guardar configuración actual
    tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;

    // Desactivar modo canónico y eco
    newt.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);

    // Enviar secuencia ESC[6n para pedir posición
    // printf("\x1B[6n");
    std::cout << "\x1B[6n";
	fflush(stdout);
	// std::cout << "\x1b[6n" << std::flush;

    // Leer respuesta: ESC [ fila ; columna R
    char buf[32];
    size_t i = 0;
    while (i < sizeof(buf) - 1) {
        char c;
        if (read(STDIN_FILENO, &c, 1) != 1) 
			break;
        buf[i++] = c;
        if (c == 'R') 
		break;
    }
    buf[i] = '\0';

    // Restaurar configuración original
    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);

    if (sscanf(buf, "\x1b[%d;%dR", &pos.y, &pos.x) != 2) {
        pos.x = -1;
		pos.y = -1;
    }

	return pos;
}

// 	printf("\x1B[6n");
// 	if(getch() != '\x1B') 
// 		return pos;
// 	if(getch() != '\x5B') 
// 		return pos;

// 	int in;
// 	pos.y = 0;
// 	while((in = getch()) != ';')
// 		pos.y = pos.y * 10 + in - '0';	
// 	pos.x = 0;
// 	while((in = getch()) != 'R')
// 		pos.x = pos.x * 10 + in - '0';

//     return pos;
// }

int wherex(){
	COORD pos;
	pos = wherexy();

	return pos.x;
}
  
int wherey(){
	COORD pos;
	pos = wherexy();

	return pos.y;
} 

void setCursorType(int height, int visible)
{
    (void)height;

	if(visible)
		// printf("\x1B[?25h");
        std::cout << "\x1B[?25h";
	else
		// printf("\x1B[?25l");	
        std::cout << "\x1B[?25l"; 
    fflush(stdout);    	
}

void putch(const char c){
	// printf("%c", c);
    std::cout << c;
    fflush(stdout);    	
}
  
void cputs(const char*str){
	// printf("%s", str);
    std::cout << str;
    fflush(stdout);    	
}
