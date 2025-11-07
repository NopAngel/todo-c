#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <unistd.h>

#define MAX_TODOS 100
#define MAX_LENGTH 100

typedef struct {
    char text[MAX_LENGTH];
    int done;
} TodoItem;

typedef struct {
    TodoItem todos[MAX_TODOS];
    TodoItem done[MAX_TODOS];
    int todo_count;
    int done_count;
    int selected_todo;
    int selected_done;
    int current_section;
} TodoApp;

TodoApp app = {0};
struct termios original_termios;

void disable_raw_mode() {
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &original_termios);
}

void enable_raw_mode() {
    tcgetattr(STDIN_FILENO, &original_termios);
    atexit(disable_raw_mode);
    struct termios raw = original_termios;
    raw.c_lflag &= ~(ECHO | ICANON);
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw);
}

void init_app() {
    strcpy(app.todos[0].text, "Hello");
    app.todos[0].done = 0;
    strcpy(app.todos[1].text, "Test");
    app.todos[1].done = 0;
    strcpy(app.todos[2].text, "xd");
    app.todos[2].done = 0;
    app.todo_count = 3;

    strcpy(app.done[0].text, "LOL");
    app.done[0].done = 1;
    strcpy(app.done[1].text, "XDD");
    app.done[1].done = 1;
    strcpy(app.done[2].text, "JJKFDAKJDJKFDA");
    app.done[2].done = 1;
    app.done_count = 3;
    
    app.current_section = 0;
    app.selected_todo = 0;
    app.selected_done = 0;
}

void draw_ui() {
    printf("\033[2J\033[H");
    printf(" TODO                    DONE\n");
    printf("──────────────────────── ────────────────────────\n");
    
    int max_rows = (app.todo_count > app.done_count) ? app.todo_count : app.done_count;
    
    for (int i = 0; i < max_rows; i++) {
        if (i < app.todo_count) {
            if (app.current_section == 0 && i == app.selected_todo) {
                printf("> ");
            } else {
                printf("  ");
            }
            printf("- [ ] %-18s", app.todos[i].text);
        } else {
            printf("                      ");
        }
        
        printf(" ");
        
        if (i < app.done_count) {
            if (app.current_section == 1 && i == app.selected_done) {
                printf("> ");
            } else {
                printf("  ");
            }
            printf("- [x] %-18s", app.done[i].text);
        }
        
        printf("\n");
    }
    
    printf("\n\n\nShortcuts: n=New  r=Rename  Tab=Switch  Enter=Toggle  q=Quit\n\n\n");
}

void show_input_dialog(const char* prompt, char* buffer) {
    printf("\033[%d;1H", 3 + ((app.current_section == 0) ? app.todo_count : app.done_count) + 4);
    printf("%s", prompt);
    
    int pos = 0;
    char c;
    
    printf("\033[?25h");
    fflush(stdout);
    
    while (1) {
        read(STDIN_FILENO, &c, 1);
        
        if (c == '\n') {
            break;
        } else if (c == 127 || c == 8) {
            if (pos > 0) {
                pos--;
                buffer[pos] = '\0';
                printf("\b \b");
                fflush(stdout);
            }
        } else if (c >= 32 && c <= 126 && pos < MAX_LENGTH - 1) {
            buffer[pos] = c;
            pos++;
            buffer[pos] = '\0';
            printf("%c", c);
            fflush(stdout);
        }
    }
    
    printf("\033[?25l");
    buffer[pos] = '\0';
}

void add_new_todo() {
    if (app.todo_count < MAX_TODOS) {
        char new_todo[MAX_LENGTH] = "";
        show_input_dialog("New TODO: ", new_todo);
        
        if (strlen(new_todo) > 0) {
            strcpy(app.todos[app.todo_count].text, new_todo);
            app.todos[app.todo_count].done = 0;
            app.todo_count++;
            app.selected_todo = app.todo_count - 1;
        }
    } else {
        printf("\033[%d;1H", 3 + app.todo_count + 4);
        printf("Max TODOs reached! (%d)", MAX_TODOS);
        usleep(2000000);
    }
}

void rename_current_item() {
    char new_name[MAX_LENGTH] = "";
    
    if (app.current_section == 0) {
        show_input_dialog("Rename TODO: ", new_name);
    } else {
        show_input_dialog("Rename DONE: ", new_name);
    }
    
    if (strlen(new_name) > 0) {
        if (app.current_section == 0) {
            strcpy(app.todos[app.selected_todo].text, new_name);
        } else {
            strcpy(app.done[app.selected_done].text, new_name);
        }
    }
}

void move_to_done() {
    if (app.current_section == 0 && app.todo_count > 0) {
        if (app.done_count < MAX_TODOS) {
            strcpy(app.done[app.done_count].text, app.todos[app.selected_todo].text);
            app.done[app.done_count].done = 1;
            app.done_count++;
        }
        
        for (int i = app.selected_todo; i < app.todo_count - 1; i++) {
            strcpy(app.todos[i].text, app.todos[i + 1].text);
        }
        app.todo_count--;
        
        if (app.selected_todo >= app.todo_count && app.todo_count > 0) {
            app.selected_todo = app.todo_count - 1;
        }
    }
}

void move_to_todo() {
    if (app.current_section == 1 && app.done_count > 0) {
        if (app.todo_count < MAX_TODOS) {
            strcpy(app.todos[app.todo_count].text, app.done[app.selected_done].text);
            app.todos[app.todo_count].done = 0;
            app.todo_count++;
        }
        
        for (int i = app.selected_done; i < app.done_count - 1; i++) {
            strcpy(app.done[i].text, app.done[i + 1].text);
        }
        app.done_count--;
        
        if (app.selected_done >= app.done_count && app.done_count > 0) {
            app.selected_done = app.done_count - 1;
        }
    }
}

int main() {
    enable_raw_mode();
    init_app();
    
    char c;
    while (1) {
        draw_ui();
        read(STDIN_FILENO, &c, 1);
        
        switch (c) {
            case 'q':
                printf("\033[2J\033[H");
                return 0;
                
            case 'n':
                if (app.current_section == 0) {
                    add_new_todo();
                }
                break;
                
            case '\t':
                app.current_section = !app.current_section;
                break;
                
            case 'r':
                if ((app.current_section == 0 && app.todo_count > 0) || 
                    (app.current_section == 1 && app.done_count > 0)) {
                    rename_current_item();
                }
                break;
                
            case '\n':
                if (app.current_section == 0 && app.todo_count > 0) {
                    move_to_done();
                } else if (app.current_section == 1 && app.done_count > 0) {
                    move_to_todo();
                }
                break;
                
            case 27:
                read(STDIN_FILENO, &c, 1);
                if (c == '[') {
                    read(STDIN_FILENO, &c, 1);
                    
                    if (app.current_section == 0 && app.todo_count > 0) {
                        if (c == 'A' && app.selected_todo > 0) {
                            app.selected_todo--;
                        } else if (c == 'B' && app.selected_todo < app.todo_count - 1) {
                            app.selected_todo++;
                        }
                    } else if (app.current_section == 1 && app.done_count > 0) {
                        if (c == 'A' && app.selected_done > 0) {
                            app.selected_done--;
                        } else if (c == 'B' && app.selected_done < app.done_count - 1) {
                            app.selected_done++;
                        }
                    }
                }
                break;
        }
    }
    
    return 0;
}
