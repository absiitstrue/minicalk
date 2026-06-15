#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <unistd.h>

#define ROWS 4
#define COLS 4

const char *buttons[ROWS][COLS] = {
    {"7", "8", "9", "/"},
    {"4", "5", "6", "*"},
    {"1", "2", "3", "-"},
    {"C", "0", "=", "+"}
};

double current_val = 0;
double prev_val = 0;
char op = ' ';
char display[64] = "0";
int is_new_number = 1;

struct termios orig_termios;

void reset_terminal_mode() {
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &orig_termios);
}

void set_raw_mode() {
    tcgetattr(STDIN_FILENO, &orig_termios);
    atexit(reset_terminal_mode);
    struct termios raw = orig_termios;
    raw.c_lflag &= ~(ECHO | ICANON);
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw);
}

void draw(int sel_row, int sel_col) {
    printf("\033[2J\033[H");
    printf("=== CONSOLE CALC ===\n");
    printf("--------------------\n");
    printf("  %14s  \n", display);
    printf("--------------------\n");

    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            if (r == sel_row && c == sel_col) {
                printf("\033[7m[%s]\033[0m ", buttons[r][c]);
            } else {
                printf(" %s  ", buttons[r][c]);
            }
        }
        printf("\n\n");
    }
    printf("Use Arrows to move, Enter to select, 'q' to quit\n");
    fflush(stdout);
}

void calculate() {
    double second = atof(display);
    switch (op) {
        case '+': prev_val += second; break;
        case '-': prev_val -= second; break;
        case '*': prev_val *= second; break;
        case '/': 
            if (second != 0) prev_val /= second; 
            else {
                strcpy(display, "Error");
                return;
            }
            break;
        default: prev_val = second; break;
    }
    snprintf(display, sizeof(display), "%g", prev_val);
}

void handle_select(int r, int c) {
    const char *val = buttons[r][c];

    if (val[0] >= '0' && val[0] <= '9') {
        if (is_new_number || strcmp(display, "0") == 0 || strcmp(display, "Error") == 0) {
            strcpy(display, val);
            is_new_number = 0;
        } else {
            if (strlen(display) < sizeof(display) - 1) {
                strcat(display, val);
            }
        }
    } else if (strcmp(val, "C") == 0) {
        strcpy(display, "0");
        prev_val = 0;
        op = ' ';
        is_new_number = 1;
    } else if (strcmp(val, "=") == 0) {
        calculate();
        op = ' ';
        is_new_number = 1;
    } else {
        calculate();
        op = val[0];
        is_new_number = 1;
    }
}

int main() {
    set_raw_mode();
    int row = 0, col = 0;
    char c;

    while (1) {
        draw(row, col);
        c = getchar();

        if (c == 'q' || c == 'Q') break;

        if (c == '\033') { 
            if (getchar() == '[') {
                switch (getchar()) {
                    case 'A': if (row > 0) row--; break;
                    case 'B': if (row < ROWS - 1) row++; break;
                    case 'C': if (col < COLS - 1) col++; break;
                    case 'D': if (col > 0) col--; break;
                }
            }
        } 
        else if (c == '\n' || c == '\r') {
            handle_select(row, col);
        }
    }

    printf("\033[H\033[2J");
    return 0;
}