#include <stdio.h>
#include <stdlib.h>  
#include <unistd.h>
#include <stdatomic.h>
#include <pthread.h>
#include <string.h>
#include <stdint.h>
#include "shapes.h"
#include "music.h"

typedef struct cell {
    int value;
    enum Colours colour;
} cell_t;

typedef struct point {
    int x;
    int y;
} point_t;

const int W = 22;
const int H = 30;

cell_t board[H][W];
uint64_t game_tick; 

shape_t shape;
point_t shape_pos = {.x=0, .y=0};
_Atomic char user_input = ' ';

int tick_speed;
int drop_amount;
int collision_counter;
int collision_timer;
int gravity_timer;
int gravity_penalty;
int gravity_penalty_time;
int clear_timer;

int tick();

int main(int argc, char** argv){
    init_sounds();
    system("stty -icanon -echo");
    while (1) {
        int resume = tick();
        if (!resume) break;
    }
    system("stty sane");
    printf("\033[2J\033[H");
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
        gravity_penalty = 10;
        gravity_penalty_time = 1500;
    } else if (difficulty=='1') {
        drop_amount = 2;
        collision_timer = 50;
        gravity_timer = 50;
        gravity_penalty = 10;
        gravity_penalty_time = 1000;
    } else if (difficulty=='2') {
        drop_amount = 2;
        collision_timer = 25;
        gravity_timer = 30;
        gravity_penalty = 10;
        gravity_penalty_time = 500;
    } else if (difficulty=='3') {
        drop_amount = 2;
        collision_timer = 20;
        gravity_timer = 20;
        gravity_penalty = 10;
        gravity_penalty_time = 100;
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

int bottom_cleared_levels() {
    int clear = 0;
    for (int i=H-1;i>-1;i--) {
        int is_full = 1;
        for (int j=0;j<W;j++) {
            if (board[i][j].value==0) {
                is_full=0;
                break;      
            }
        }
        if (!is_full) {
            break;
        }
        clear++;
    }
    return clear;
}

int shift_board(int cleared) {
    for (int i=H-1-cleared;i>-1;i--) {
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

int print_colour(enum Colours colour) {
    static const char *ansi[] = {
        [RED]    = "\x1b[38;5;196m",
        [GREEN]  = "\x1b[38;5;46m",
        [BLUE]   = "\x1b[38;5;21m",
        [YELLOW] = "\x1b[38;5;226m",
        [ORANGE] = "\x1b[38;5;208m",
        [PURPLE] = "\x1b[38;5;129m",
        [WHITE]  = "\x1b[38;5;15m",
        [BLACk]  = "\x1b[38;5;16m",
    };
    return printf("%s██\x1b[0m", ansi[colour]);
}

void print_screen(shape_t *shape){
    printf("\033[2J\033[H");
    printf(
    "=============================================\n\n"
    "████████╗███████╗████████╗██████╗ ██╗███████╗\n"
    "╚══██╔══╝██╔════╝╚══██╔══╝██╔══██╗██║██╔════╝\n"
    "   ██║   █████╗     ██║   ██████╔╝██║███████╗\n"
    "   ██║   ██╔══╝     ██║   ██╔══██╗██║╚════██║\n"
    "   ██║   ███████╗   ██║   ██║  ██║██║███████║\n"
    "   ╚═╝   ╚══════╝   ╚═╝   ╚═╝  ╚═╝╚═╝╚══════╝\n\n"
    "=============================================\n\n"
    );
    
    printf("Shape Pos: (%d, %d)\n", shape_pos.x, shape_pos.y);
    printf("Move the shape around with A,S,D!\n\n");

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
                    print_colour(shape->colour);
                } else {
                    board[i-1][j-1].value==0 ? printf(". ") : print_colour(board[i-1][j-1].colour);
                }
            } else {
                board[i-1][j-1].value==0 ? printf(". ") : print_colour(board[i-1][j-1].colour);
            }
        }
        printf("\n");
    }

    printf("\n\nPress q to exit, r to rotate, and z to return to menu\n");
    return;
}

void *get_input(void *arg) {
    char c;
    while (scanf(" %c", &c) == 1) {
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

int tick() {
    char c;
    while(1) {
        printf("\033[2J\033[H");
        printf(
            "=============================================\n\n"
            "████████╗███████╗████████╗██████╗ ██╗███████╗\n"
            "╚══██╔══╝██╔════╝╚══██╔══╝██╔══██╗██║██╔════╝\n"
            "   ██║   █████╗     ██║   ██████╔╝██║███████╗\n"
            "   ██║   ██╔══╝     ██║   ██╔══██╗██║╚════██║\n"
            "   ██║   ███████╗   ██║   ██║  ██║██║███████║\n"
            "   ╚═╝   ╚══════╝   ╚═╝   ╚═╝  ╚═╝╚═╝╚══════╝\n\n"
            "=============================================\n\n"
            );
        printf("Select Your Option\n");
        printf("0: Easy, 1: Medium, 2: Hard, 3: Extreme, 4: Shape Previewer, q: exit\n");

        if (scanf(" %c", &c) != 1 || c == 'q') { return 0;}   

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

    int resume = 1;
    reset_shape();
    init_game(c);
    pthread_t tid;
    pthread_create(&tid, NULL, get_input, &shape);
    set_music_speed(gravity_timer);
    start_music();

    while (1) {
        //apply user input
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
                if (ok != 1) { resume = 0; goto cleanup; }
                play_sound(SFX_ROTATE);
                break;
            }

            case 'q': resume = 0; goto cleanup;
            case 'z': goto cleanup;
            default: break;
        }
        print_screen(&shape);

        //apply gravity
        if (game_tick%gravity_timer==0) {
            if (can_place(&shape, shape_pos.x, shape_pos.y+drop_amount)){
                shape_pos.y+=drop_amount;  
            } else if (can_place(&shape, shape_pos.x, shape_pos.y+1)){
                shape_pos.y+=1;  
            } 
        }

        print_screen(&shape);

        // updated board if collision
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

        // shift board
        int cleared = bottom_cleared_levels();
        if (cleared > 0) play_sound(SFX_CLEAR);
        shift_board(cleared);
        print_screen(&shape);

        //check if over
        if (is_game_over()) {
            play_sound(SFX_GAMEOVER);
            goto cleanup;
        }

        //update gravity timer 
        if (game_tick%gravity_penalty_time==0 && gravity_timer > gravity_penalty) {
            gravity_timer-=gravity_penalty;
            if (gravity_timer<5) {
                gravity_timer=5;
            }
            set_music_speed(gravity_timer);
        }

        usleep(tick_speed);  //100 fps
        game_tick++;
    }

    cleanup:
        stop_music();
        pthread_cancel(tid);
        pthread_join(tid, NULL);
        for (int i = 0; i < shape.height; i++) {
            free(shape.mat[i]);
        }
        free(shape.mat);
    return resume;
}
