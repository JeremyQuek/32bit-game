#include <stdio.h>
#include <stdlib.h>  
#include <unistd.h>
#include <pthread.h>
#include <stdatomic.h>
#include <string.h> 
#include <time.h>
#include "shapes.h"

const int W = 22;
const int H = 30;
typedef struct point {
    int x;
    int y;
} point_t;

pthread_mutex_t shape_lock = PTHREAD_MUTEX_INITIALIZER;
point_t shape_pos = {.x=0, .y=0};
_Atomic char user_input = ' ';

int render_screen();

int main(int argc, char** argv){
    srand(time(NULL));
    while (1) {
        int resume = render_screen();
        if (!resume) break;
    }
    return 0;
}

int preview() {
    srand(time(NULL));
    while (1) {
        int resume = render_screen();
        if (!resume) break;
    }
    return 0;
}

int can_place(shape_t *shape, int pos_x, int pos_y) {
    for (int i =0; i<shape->height;i++) {
        for (int j =0; j<shape->width; j++) {
            if (shape->mat[i][j]==1 && (i+pos_y<0 || i+pos_y>H-1 || j+pos_x<0 || j+pos_x>W-1)) {
                return 0;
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

void print_board(shape_t *shape){    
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
                shape->mat[i-1-shape_pos.y][j-1-shape_pos.x] ? print_colour(shape->colour) : printf("  ");
            } else {
                printf(". ");
            }
        }
        printf("\n");
    }
    return;
}

void *get_input(void *arg) {
    shape_t *shape = (shape_t *)arg;
    char c;

    while (scanf(" %c", &c) == 1) {
        switch (c) {
            case 'w':
                pthread_mutex_lock(&shape_lock);
                if (can_place(shape, shape_pos.x, shape_pos.y-1)) shape_pos.y--;
                pthread_mutex_unlock(&shape_lock);
                break;

            case 'a':
                pthread_mutex_lock(&shape_lock);
                if (can_place(shape, shape_pos.x-1, shape_pos.y)) shape_pos.x--;
                pthread_mutex_unlock(&shape_lock);
                break;

            case 's':
                pthread_mutex_lock(&shape_lock);
                if (can_place(shape, shape_pos.x, shape_pos.y+1))shape_pos.y++;
                pthread_mutex_unlock(&shape_lock);
                break;

            case 'd':
                pthread_mutex_lock(&shape_lock);
                if (can_place(shape, shape_pos.x+1, shape_pos.y))shape_pos.x++;
                pthread_mutex_unlock(&shape_lock);
                break;

            case 'q':
            case 'z':
                atomic_store(&user_input, c);
                return NULL;          
            case 'r':
                atomic_store(&user_input, c);
                break;
        }
    }
    return NULL;
}

int render_screen() {
    shape_t shape;
    shape_pos.x=0, shape_pos.y=0;

    while(1) {
        printf("\033[2J\033[H");
        printf("Enter the shape you would like to create\n");
        printf("0: I, 1: O, 2: T, 3: L, 4: J, 5: S, 6: Z, q: exit\n");

        char c;
        if (scanf(" %c", &c) != 1 || c == 'q') return 0;   

        if (c < '0' || c > '6') {
            while ((c = getchar()) != '\n' && c != EOF);   
            continue;
        }

        enum Shapes shape_type = (enum Shapes)(c - '0');

        if (init_shape(&shape, shape_type) != 1) {
            printf("\nError allocating memory for shape\n");
            return 0;
        }
        // skip BLACk so the shape is always visible
        shape.colour = rand() % BLACk;
        break;
    }

    fflush(stdout);
    int resume = 1;

    pthread_t tid2;
    pthread_create(&tid2, NULL, get_input, &shape);
    system("stty -icanon -echo");

    while (1) {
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
        printf("Move the shape around with W,A,S,D!\n\n");

        print_board(&shape);
        
        printf("\n\nPress q to exit, r to rotate, and z to return\n");

        int go_cleanup=0;
        switch (atomic_exchange(&user_input, ' ')) {
            case 'r': 
                pthread_mutex_lock(&shape_lock);
                int ok = smart_rotate(&shape);
                if (ok != 1) { resume = 0; go_cleanup=1; }
                pthread_mutex_unlock(&shape_lock);
                break;
            case 'q': resume = 0; go_cleanup=1;
            case 'z': go_cleanup =1;  
            default: break;
        }

        usleep(16000);  

        if (go_cleanup) {
            goto cleanup;
        }
    }

    cleanup:
        system("stty sane");
        pthread_cancel(tid2);
        pthread_join(tid2, NULL);
        for (int i = 0; i < shape.height; i++) {
            free(shape.mat[i]);
        }
        free(shape.mat);

    return resume;
}
