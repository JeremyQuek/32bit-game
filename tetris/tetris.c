#include <stdio.h>
#include <stdlib.h>  
#include <unistd.h>
#include <stdatomic.h>
#include <pthread.h>
#include <string.h>
#include <stdint.h>
#include "shapes.h"
#include "unicode_art.h"
#include "music.h"

typedef struct cell {
    int value;
    enum Colours colour;
} cell_t;

typedef struct point {
    int x;
    int y;
} point_t;

const int W = 20;
const int H = 30;

cell_t board[H][W];

shape_t shape;
point_t shape_pos;
_Atomic char user_input = ' ';

int drop_amount;
int collision_timer;
int gravity_timer;
int gravity_penalty;
int gravity_penalty_time;
int clear_timer;
int score = 0;
uint64_t game_tick=0; 
int tick_speed=1000;
int collision_counter=0;
int clear_points[4] = {40,100,300,1200};

const char* clear_screen = "\033[2J\033[H";

int run_game();
void print_screen(shape_t *shape);

int main(int argc, char** argv){
    setvbuf(stdout, NULL, _IOFBF, 1 << 17);   // 128KB: whole frame = 1 write()
    init_sounds();
    system("stty -icanon -echo");
    while (1) {
        int exit = run_game();
        if (exit) break;
    }
    system("stty sane");
    printf("%s", clear_screen);
    return 0;
}

void init_game(char difficulty) {
    tick_speed = 10000;
    game_tick = 0;
    collision_counter = 0;

    if (difficulty=='0') {
        drop_amount = 1;
        collision_timer = 80;
        gravity_timer = 80;
        gravity_penalty = 5;
        gravity_penalty_time = 6000;
    } else if (difficulty=='1') {
        drop_amount = 2;
        collision_timer = 50;
        gravity_timer = 50;
        gravity_penalty = 5;
        gravity_penalty_time = 3000;
    } else if (difficulty=='2') {
        drop_amount = 2;
        collision_timer = 35;
        gravity_timer = 35;
        gravity_penalty = 5;
        gravity_penalty_time = 3000;
    } else if (difficulty=='3') {
        drop_amount = 2;
        collision_timer = 25;
        gravity_timer = 25;
        gravity_penalty = 5;
        gravity_penalty_time = 3000;
    }

    for (int i=0;i<H; i++) {
        for (int j=0;j<W;j++) {
            board[i][j]=(cell_t) {.value=0,.colour=WHITE};
        } 
    }
}

int is_game_over() {
    for (int i=0; i<W;i++) {
        if (board[0][i].value==1) {
            return 1;
        }
    }
    return 0;
}

void bottom_cleared_levels(int* level, int *cleared) {
    int found =0;
    int cleared_levels = 0;
    for (int i=H-1;i>-1;i--) {
        int is_full = 1;
        for (int j=0;j<W;j++) {
            if (board[i][j].value==0) {
                is_full=0;
                break;      
            }
        }

        if (is_full) {
            if (!found) {
                *level = i;
                found = 1;
            }
            cleared_levels++;
        } else if (found) {
            break;
        }
    }
    *cleared = cleared_levels;
}

void animate_clearing(int level, int cleared) {
    for (int j=0;j<W/2;j++) {
        for (int i = level - cleared + 1; i <= level; i++) {
            board[i][W/2-1-j].value=0;
            board[i][W/2+j].value=0;
        }
        print_screen(&shape);
        usleep(20000);
    }
}

int shift_board(int level, int cleared) {
    animate_clearing(level, cleared);
    for (int i=level-cleared;i>-1;i--) {
        for (int j=0;j<W;j++) {
            board[i + cleared][j] = board[i][j];    
        }
    }
    for (int i = 0; i < cleared; i++) {
        for (int j=0;j<W;j++) {
        board[i][j] = (cell_t){.value = 0, .colour = WHITE};
        }
    }
}

int detect_collision() {
    for (int i =0; i<shape.height;i++) {
        for (int j =0; j<shape.width; j++) {
            if (shape.mat[i][j]==1) {
                if (i+shape_pos.y==H-1) {
                    return 1;
                } 
                int i2,j2;
                i2 = i + 1 + shape_pos.y, j2 = j + shape_pos.x;
                if (i2>-1 && i2 < H && j2>-1 && j2 <W && board[i2][j2].value==1) {
                    return 1;
                }
            }
        }
    }
    return 0;
}

void update_board() {
    for (int i =0; i<shape.height;i++) {
        for (int j =0; j<shape.width; j++) {
            if (shape.mat[i][j]==1 && i+shape_pos.y>=0) {
                board[i+shape_pos.y][j+shape_pos.x]=(cell_t) {.value=1,.colour=shape.colour};
            }
        }
    }
}

void reset_shape() {
    int shape_type = rand() % 6;
    init_shape(&shape, shape_type);
    shape.colour = rand() %8;
    shape_pos.y=-4, shape_pos.x=W/2 - (shape.width)/2-1;
}

int can_place(shape_t *shape, int pos_x, int pos_y) {
    for (int i =0; i<shape->height;i++) {
        for (int j =0; j<shape->width; j++) {
            if (shape->mat[i][j]==1) {
                if ((i+pos_y<-4 || i+pos_y>H-1 || j+pos_x<0 || j+pos_x>W-1)) {
                    return 0;
                } else if (i + pos_y >= 0 && board[i + pos_y][j + pos_x].value == 1) {
                    return 0;
                }
            }
        }
    }
    return 1;
}

int can_rotate(shape_t *shape, int pos_x, int pos_y) {
    shape_t new_shape = *shape;

    new_shape.mat = malloc(shape->height * sizeof(int *));
    if (!new_shape.mat) return 0;
    for (int i = 0; i < shape->height; i++) {
        new_shape.mat[i] = malloc(shape->width * sizeof(int));
        if (!new_shape.mat[i]) {
            for (int k = 0; k < i; k++) free(new_shape.mat[k]);
            free(new_shape.mat);
            return 0;
        }
        memcpy(new_shape.mat[i], shape->mat[i], shape->width * sizeof(int));
    }

    int ok = rotate(&new_shape) == 1
          && can_place(&new_shape, pos_x, pos_y);

    for (int i = 0; i < new_shape.height; i++) free(new_shape.mat[i]);
    free(new_shape.mat);
    return ok;
}

int smart_rotate(shape_t *shape) {
    int potential[25][2] =  {
        {0,0},
        {-1,0},{1,0},{0,-1},{0,1},               
        {-1,-1},{1,-1},{-1,1},{1,1},             
        {-2,0},{2,0},{0,-2},{0,2},              
        {-2,-1},{2,-1},{-2,1},{2,1},
        {-1,-2},{1,-2},{-1,2},{1,2},
        {-2,-2},{2,-2},{-2,2},{2,2}             
    };
    for (int i=0; i<25;i++) {
        int dx=potential[i][0],dy=potential[i][1];
        if (can_rotate(shape, shape_pos.x+dx, shape_pos.y+dy)) {
            shape_pos.x+=dx, shape_pos.y+=dy;
            if (rotate(shape)!=1) {
                return -1;
            }
            break;
        }
    }
    return 1;
}

int print_colour_boxes(enum Colours colour) {
    return printf("%s", boxes[colour]);
}

void print_score_line(int score, int line) {
    char buf[16];
    snprintf(buf, sizeof buf, "%d", score);
    static const char *rainbow[5] = {"\033[31m", "\033[33m", "\033[32m", "\033[36m", "\033[35m"};
    const char *c = rainbow[line];
    if (line == 0) {
        printf("%s╔═══════╗\033[0m", c);
    } else if (line == 4) {
        printf("%s╚═══════╝\033[0m", c);
    } else {
        int row = line - 1;
        printf("%s║\033[0m %s %s║\033[0m  ", c, row == 1 ? "\033[1mSCORE\033[0m" : "     ", c);
        for (char *p = buf; *p; p++) printf("%s ", digits[*p - '0'][row]);
    }
}

void print_screen(shape_t *shape){
    printf("%s", clear_screen);
    printf("%s", title_card);
    for (int i = 0;i<H+2; i ++) {
        for (int j = 0;j<W+2;j++) {
        
            if (i==0 && j==0) {
                printf("┌");
            } 
            else if (i==0 && j==W+1) {
                printf("┐");
            }
            else if (i==H+1 && j==0) {
                printf("└");
            }
            else if (i==H+1 && j==W+1) {
                printf("┘");
            }
            else if (j==0 || j==W+1) {
                printf("│");
            } 
            else if (i==0 || i==H+1) {
                printf("──");
            }
            else if (i-1>=shape_pos.y && i-1<shape_pos.y+shape->height && j-1>=shape_pos.x && j-1<shape_pos.x+shape->width) {
                if (shape->mat[i-1-shape_pos.y][j-1-shape_pos.x]) {
                    print_colour_boxes(shape->colour);
                } else {
                    board[i-1][j-1].value==0 ? printf(". ") : print_colour_boxes(board[i-1][j-1].colour);
                }
            } else {
                board[i-1][j-1].value==0 ? printf(". ") : print_colour_boxes(board[i-1][j-1].colour);
            }
        }
        if (i >= H - 3) {
            printf("  ");
            print_score_line(score, i - (H - 3));
        }
        printf("\n");
    }
    printf("Shape Pos: (%d, %d)\n", shape_pos.x, shape_pos.y);
    printf("Move the shape around with ←,↓,→!\n\n");
    printf("Press q to exit, r to rotate, and z to return to menu\n");
    fflush(stdout);
    return;
}

void *get_input(void *arg) {
    int c;
    while ((c = getchar()) != EOF) {
        if (c == '\033') {
            if (getchar() != '[') continue;
            switch (getchar()) {
                case 'B': c = 's'; break;
                case 'C': c = 'd'; break;
                case 'D': c = 'a'; break;
                default: continue;
            }
        }
        switch (c) {
            case 'a':
            case 's':
            case 'd':
            case 'r':
                atomic_store(&user_input, c);
                break;
            case 'q':
            case 'z':
                atomic_store(&user_input, c);
                return NULL;   
            default: break;  
        }
    }
    return NULL;
}

int tick(int *exit) {
    // 1) apply user input
    switch (atomic_exchange(&user_input, ' ')) {
        case 'a':
            if (can_place(&shape, shape_pos.x-1, shape_pos.y)) shape_pos.x--;
            break;

        case 's':
            if (can_place(&shape, shape_pos.x, shape_pos.y+drop_amount)){
                shape_pos.y+=drop_amount;  
            } else if (can_place(&shape, shape_pos.x, shape_pos.y+1)){
                shape_pos.y+=1;  
            } 
            break;

        case 'd':
            if (can_place(&shape, shape_pos.x+1, shape_pos.y))shape_pos.x++;
            break;

        case 'r': {
            int ok = smart_rotate(&shape);
            if (ok != 1) { *exit = 1; return 0; }
            play_sound(SFX_ROTATE);
            break;
        }

        case 'q': *exit = 1; return 0;
        case 'z': return 0;
        default: break;
    }
    print_screen(&shape);

    // 2) apply gravity
    if (game_tick%gravity_timer==0) {
        if (can_place(&shape, shape_pos.x, shape_pos.y+drop_amount)){
            shape_pos.y+=drop_amount;  
        } else if (can_place(&shape, shape_pos.x, shape_pos.y+1)){
            shape_pos.y+=1;  
        } 
    }

    print_screen(&shape);

    // 3) updated board if collision
    if (detect_collision()) {
        collision_counter++;
    } else {
        collision_counter =0;
    }
     
    if (collision_counter>0 && collision_counter>=collision_timer) {
        update_board();
        reset_shape();
        play_sound(SFX_LAND);
    }

    // 4) shift board
    int clear_level, cleared;
    bottom_cleared_levels(&clear_level, &cleared);
    if (cleared>0) {
        score+=(H-clear_level)* clear_points[cleared-1];
        play_sound(SFX_CLEAR);
        shift_board(clear_level, cleared);
    }

    // 5) check if over
    if (is_game_over()) {
        play_sound(SFX_GAMEOVER);
        return 0;
    }

    // 6) update gravity timer 
    if (game_tick%gravity_penalty_time==0 && gravity_timer > gravity_penalty) {
        gravity_timer-=gravity_penalty;
        if (gravity_timer<15) {
            gravity_timer=15;
        }
        set_music_speed(gravity_timer);
    }

    usleep(tick_speed);  //100 fps
    game_tick++;
    return 1;
}

int run_game() {
    //main menu
    char c;
    while(1) {
        printf("%s", clear_screen);
        printf("%s", title_card);
        for (int i = 0;i<H+2; i ++) {
            for (int j = 0;j<W+2;j++) {
            
                if (i==0 && j==0) {
                    printf("┌");
                } 
                else if (i==0 && j==W+1) {
                    printf("┐");
                }
                else if (i==H+1 && j==0) {
                    printf("└");
                }
                else if (i==H+1 && j==W+1) {
                    printf("┘");
                }
                else if (j==0 || j==W+1) {
                    printf("│");
                } 
                else if (i==0 || i==H+1) {
                    printf("──");
                }
                else {
                    printf(". ");
                }
                
            }
            printf("\n");
        }
        printf("\nSelect Your Difficulty\n");
        printf("0: Easy, 1: Medium, 2: Hard, 3: Extreme, 4: Shape Previewer, q: exit\n");

        fflush(stdout);
        if (scanf(" %c", &c) != 1 || c == 'q') {return 1;}   

        if (c == '4') {
            system("./out/previewer");
            system("stty -icanon -echo");  // previewer resets the terminal on exit
            continue;
        }

        if (c < '0' || c > '3') {
            while ((c = getchar()) != '\n' && c != EOF);   
            continue;
        }
        break;
    }

    fflush(stdout);

    int exit = 0;
    reset_shape();
    init_game(c);
    pthread_t tid;
    pthread_create(&tid, NULL, get_input, &shape);
    set_music_speed(gravity_timer);
    start_music();

    while (tick(&exit));

    cleanup:
        stop_music();
        pthread_cancel(tid);
        pthread_join(tid, NULL);
        for (int i = 0; i < shape.height; i++) {
            free(shape.mat[i]);
        }
        free(shape.mat);
    return exit;
}
