#include <math.h>
#include <stdio.h>
#include <stdlib.h>  
#include <unistd.h>
#include <pthread.h>
#include <stdatomic.h>
#include <time.h>
#include "unicode_art.h"
#include "music.h"
#include "cells.h"
#include "levels.h"

#define MAX_SPEED 1
#define STARTING_BALL_COUNT 5
#define MAX_BALL_COUNT 16
#define START_PENETRATION 2

const int W=70,H=50;
cell_t screen[H][W];

const int quadrant[4][2] = {
    {1,-1},
    {-1,-1},
    {-1,1},
    {1,1,}
};

enum CollisionType {
    SIDE,
    TOP, 
    DIAGONAL,
    NONE,
    WALL,
};

typedef struct ball {
    double y;
    double x;
    int angle; //more sane in deg
    int r;
    int c;

    int power;
    int alive;
    double speed;
    int penetration;
    int bounce_tolerance;
} ball_t;

typedef struct slider {
    int length;
    int start_x;
    int y;
} slider_t;

typedef struct {
    int r;
    int c;
    int collide;
} collide_info_t;

ball_t balls[16];
int alive_balls = STARTING_BALL_COUNT;
const int slider_length = 8;
slider_t slider = {.length = slider_length, .start_x = W/2-slider_length/2, .y = H-3};
_Atomic char user_input = ' ';
const char* ansi_clear_sequence = "\033[2J\033[H";
int reveal_diag = 1 << 30;

int tick();
void setup();
void teardown();
void game_engine();

void clear_screen();
void print_title_card();
void render_game_over();
void render_main_menu();
void init_board(int level);
void print_menu_line(int inner, const char *color, const char *text);
void *get_input(void *arg);
void render_game(ball_t balls[], int ball_count);
void reveal_board();

void init_ball(ball_t *ball);
int travel_ball(ball_t *ball);
void update_board(collide_info_t collide_info[]);
void calculate_next_pos(int angle, double speed, double *y, double *x);
void update_bounce_angle(ball_t *ball, enum CollisionType collision_type);

int detect_box_collision(int r, int c);
int detect_wall_collision(int r, int c);
int detect_slider_collision(ball_t *ball);
int detect_collision(ball_t *ball, int dr, int dc);
enum CollisionType detect_bounced_surface(ball_t *ball, collide_info_t collide_info[]);
enum CollisionType collision_mechanic(int collide_side, int collide_top, int collide_diagonal);

int main(void) {
    setup();
    game_engine();
    teardown();
    return 0;
}

int tick() {
    render_game(balls, alive_balls);
    for (int i=0; i<alive_balls; i++) {
        travel_ball(&balls[i]);
        if (balls[i].r>H-1) balls[i].alive = 0;
        if (!balls[i].alive) {
            balls[i] = balls[alive_balls-1];
            alive_balls--;
            i--;
        }
    }
    if (alive_balls==0) return 0;

    switch (atomic_exchange(&user_input, ' ')) {
        case 'a':
            if (slider.start_x-2>=0) slider.start_x-=2;
            if (slider.start_x-1>=0) slider.start_x--;
            break;
        case 'd':
            if (slider.start_x-2<W-1-slider.length) slider.start_x+=2;
            if (slider.start_x-1<W-1-slider.length) slider.start_x++;
            break;
        case 'q':
            return -1;
        case 'z':
            return 2;
    }
    return 1;
}

void setup() {
    srand(time(NULL));
    setvbuf(stdout, NULL, _IOFBF, 1 << 17);
    pthread_t tid;
    pthread_create(&tid, NULL, get_input, NULL);
    init_breakout_sounds();
    start_music();
    system("stty -icanon -echo");
    printf("\033[?1003h\033[?1006h");   
    fflush(stdout);
}

void teardown() {
    stop_music();
    printf("\033[?1003l\033[?1006l");
    system("stty sane");
    clear_screen();
}

void init_ball(ball_t *ball) {
    ball->y = H - 2;
    ball->x = W / 2;
    ball->r = (int)ball->y;
    ball->c = (int)ball->x;
    ball->angle = rand() % 120 + 30;
    ball->speed = 1;
    ball->alive =1;
    ball->power = 1;
    ball->penetration = START_PENETRATION;
    ball->bounce_tolerance = ball->penetration;
}

void init_board(int level) {
    for (int i=0;i<H;i++) {
        for (int j=0;j<W;j++) {
            screen[i][j]=char_to_cell(levels[level][i][j]);
        }
    }
}

void print_title_card() {
    static int phase = 0;
    phase++;
    int row = 0, col = 0;
    for (const char *p = title; *p; p++) {
        unsigned char c = (unsigned char)*p;
        if (c == '\n') {
            row++;
            col = 0;
        } else if ((c & 0xC0) != 0x80) {
            double h = (col + row * 2) * 0.12 - phase * 0.15;
            int r = (int)(127 * sin(h) + 128);
            int g = (int)(127 * sin(h + 2.094) + 128);
            int b = (int)(127 * sin(h + 4.189) + 128);
            printf("\033[38;2;%d;%d;%dm", r, g, b);
            col++;
        }
        putchar(c);
    }
    printf("\033[0m");
}

void game_engine() {
    while (1) {
        while (1) {
            render_main_menu();
            char key = atomic_exchange(&user_input, ' ');
            if (key == 'q') return;
            if (key>='0' && key<='9') {
                init_board(key - '0');
                break;
            }
        }
        alive_balls = STARTING_BALL_COUNT;
        for (int i=0; i<alive_balls; i++) {
            init_ball(&balls[i]);
            // fan the balls out evenly so they don't start stacked on one cell
            balls[i].angle = 30 + i * 120 / (alive_balls > 1 ? alive_balls - 1 : 1);
        }
        reveal_board();
        while (1) {
            int status = tick();
            if (status==-1) return;
            if (status==0) {
                tick();
                stop_music();
                play_sound(SFX_LOSE);  
                usleep(500000);
                while (1) {
                    render_game_over();
                    char key = atomic_exchange(&user_input, ' ');
                    if (key == 'q') return;
                    else if (key == 'z') break;
                }
                slider.start_x = W/2 - slider.length/2;
                start_music();
                break;
            }
            if (status==2) break;
            usleep(20000);
            clear_screen();
        }
    }
}

void render_game_over() {
    static int frame = 0;
    frame++;
    const int inner = 72;   

    clear_screen();
    printf("\n");
    int row = 0;
    printf("\033[1;38;2;255;90;90m");
    for (const char *p = game_over; *p; p++) {
        putchar(*p);
        if (*p == '\n' && p[1]) {
            row++;
            printf("\033[38;2;%d;%d;%dm", 255 - row * 20, 90 - row * 18, 90 - row * 18);
        }
    }
    printf("\033[0m\n\033[90m%s\033[0m", over_box_top);
    print_menu_line(inner, "", "");
    print_menu_line(inner, "\033[1;31m", lost_banner);
    print_menu_line(inner, "", "");
    print_menu_line(inner, (frame / 25) % 2 ? "\033[1;97m" : "\033[1;33m", retry_prompt);
    print_menu_line(inner, "\033[36m", "q to quit");
    print_menu_line(inner, "", "");
    printf("\033[90m%s\033[0m", over_box_bottom);
    fflush(stdout);
    usleep(20000);
}

void clear_screen() {
    printf("%s", ansi_clear_sequence);
}

void print_menu_line(int inner, const char *color, const char *text) {
    int len = 0;
    for (const char *p = text; *p; p++) {
        if ((*p & 0xC0) != 0x80) len++;   
    }
    int left = (inner - len) / 2, right = inner - len - left;
    printf("\033[90m│\033[0m%*s%s%s\033[0m%*s\033[90m│\033[0m\n", left, "", color, text, right, "");
}

void render_main_menu() {
    static int frame = 0;
    frame++;
    const int inner = 65;   

    clear_screen();
    printf("\n");
    print_title_card();
    printf("\n\033[2;90m%*s\033[0m\n", 55, helper);
    printf("\n\033[90m%s\033[0m", menu_box_top);
    print_menu_line(inner, "", "");
    // blink the prompt every half second
    print_menu_line(inner, (frame / 25) % 2 ? "\033[1;97m" : "\033[1;33m", start_prompt);
    print_menu_line(inner, "", "");
    print_menu_line(inner, "\033[90m", controls_header);
    print_menu_line(inner, "", "");
    print_menu_line(inner, "\033[36m", "←  →  or  a  d      move the slider  ");
    print_menu_line(inner, "\033[36m", "z                   back to menu     ");
    print_menu_line(inner, "\033[36m", "q                   quit             ");
    print_menu_line(inner, "", "");
    printf("\033[90m%s\033[0m", menu_box_bottom);
    printf("\033[2;90m%*s\033[0m\n", 46, footer);
    fflush(stdout);
    usleep(20000);
}

void render_game(ball_t balls[], int ball_count) {
    print_title_card();
    for (int i = 0;i<H+2; i ++) {
        for (int j = 0;j<W+2;j++) {
            if (i + j > reveal_diag) printf(j==0 || j==W+1 ? " " : "  ");
            else if (i==0 && j==0) printf("┌");
            else if (i==0 && j==W+1) printf("┐");
            else if (i==H+1 && j==0) printf("└");
            else if (i==H+1 && j==W+1) printf("┘");
            else if (j==0 || j==W+1) printf("│");
            else if (i==0 || i==H+1) printf("──");
            else {
                int isball = 0;
                for (int k=0; k<ball_count;k++) {
                    if (i-1==balls[k].r && j-1 == balls[k].c) isball=1;
                }

                if (isball) printf("🟢");
                else if (i-1==slider.y && j-1>=slider.start_x && j-1<slider.start_x+slider.length) printf("⬜");
                else printf("%s", screen[i-1][j-1].icon);
            }
        }
        printf("\n");
    }
    printf("\nMove the slider with ←,→!\n");
    printf("Press q to exit, z to return to main menu\n");
    fflush(stdout);
}

void reveal_board() {
    for (reveal_diag = 0; reveal_diag <= H + W + 2; reveal_diag++) {
        clear_screen();
        render_game(balls, alive_balls);
        usleep(8000);
    }
}

void calculate_next_pos(int angle, double speed, double *y, double *x) {
    int normalized_angle = angle%90;
    int q = angle / 90;
    double rad = normalized_angle * M_PI / 180.0;

    double dy = (q%2==0) ? sin(rad) * speed : cos(rad) * speed;
    double dx = (q%2==0) ? cos(rad) * speed : sin(rad) * speed;

    *y += dy * quadrant[q][1];
    *x += dx * quadrant[q][0];
}

int detect_wall_collision(int r, int c) {
    return (r<0 || c<0 || c>W-1) ? 1: 0;
}
int detect_box_collision(int r, int c) {
    return (screen[r][c].type!=E.type) ? 1:0;
}
int detect_collision(ball_t *ball, int dr, int dc) {
    int r2 = ball->r + dr, c2 = ball->c + dc;
    if (r2<0 || r2>H-1 || c2<0 || c2>W-1) {

    }
    return (detect_wall_collision(r2,c2) || detect_box_collision(r2,c2)) ? 1: 0;
}

int detect_slider_collision(ball_t *ball) {
    static const int adj[4][2] = {
        {0,1},
        {1,0},
        {-1,0},
        {0,-1},
    };

    for (int k=0;k<3;k++) {
        int r2 = ball->r +adj[k][1], c2 = ball->c +adj[k][0];
        if (r2==slider.y && c2>=slider.start_x && c2<slider.start_x+slider.length) return 1;
    }
    return 0;
}


enum CollisionType collision_mechanic(int collide_side, int collide_top, int collide_diagonal) {
    if (collide_top && collide_side) return DIAGONAL;
    if (collide_side) return SIDE;
    if (collide_top) return TOP;
    if (collide_diagonal) return DIAGONAL;
    return NONE;
}
enum CollisionType detect_bounced_surface(ball_t *ball, collide_info_t collide_info[]) {
    int q = ball->angle / 90;
    int collide_side =0, collide_top = 0, collide_diagonal =0;
    if (q==0) {
        collide_top = detect_collision(ball, -1, 0);
        collide_info[0] = (collide_info_t) {.r = ball->r-1, .c =ball->c+0, .collide = collide_top};
        collide_side = detect_collision(ball, 0, 1);
        collide_info[1] = (collide_info_t) {.r = ball->r+0, .c =ball->c+1, .collide = collide_side};
        collide_diagonal = detect_collision(ball, -1, 1);
        collide_info[2] = (collide_info_t) {.r = ball->r-1, .c =ball->c+1, .collide = collide_diagonal};
    } else if (q==1) {
        collide_top = detect_collision(ball, -1, 0);
        collide_info[0] = (collide_info_t) {.r = ball->r-1, .c =ball->c+0, .collide = collide_top};
        collide_side = detect_collision(ball, 0, -1);
        collide_info[1] = (collide_info_t) {.r = ball->r+0, .c =ball->c-1, .collide = collide_side};
        collide_diagonal = detect_collision(ball, -1, -1);
        collide_info[2] = (collide_info_t) {.r = ball->r-1, .c =ball->c-1, .collide = collide_diagonal};
    } else if (q==2) {
        collide_top = detect_collision(ball, 1, 0);
        collide_info[0] = (collide_info_t) {.r = ball->r+1, .c =ball->c+0, .collide = collide_top};
        collide_side = detect_collision(ball, 0, -1);
        collide_info[1] = (collide_info_t) {.r = ball->r+0, .c =ball->c-1, .collide = collide_side};
        collide_diagonal = detect_collision(ball, 1, -1);
        collide_info[2] = (collide_info_t) {.r = ball->r+1, .c =ball->c-1, .collide = collide_diagonal};
    } else if (q==3) {
        collide_top = detect_collision(ball, 1, 0);
        collide_info[0] = (collide_info_t) {.r = ball->r+1, .c =ball->c+0, .collide = collide_top};
        collide_side = detect_collision(ball, 0, 1);
        collide_info[1] = (collide_info_t) {.r = ball->r+0, .c =ball->c+1, .collide = collide_side};
        collide_diagonal = detect_collision(ball, 1, 1);
        collide_info[2] = (collide_info_t) {.r = ball->r+1, .c =ball->c+1, .collide = collide_diagonal};
    }
    return collision_mechanic(collide_side, collide_top, collide_diagonal);
}

/*
 * COLLISION TABLE
 *  θ = ((θ_orig) % 90 + 180) % 360
 * +----------------+--------------+----------+-----------+------------------+------------+
 * | COLLIDE_FROM_X | COLLIDE_INTO | QUADRANT | DIR (x,y) | ANGLE_REFLECTION | REFL. SIGN |
 * +----------------+--------------+----------+-----------+------------------+------------+
 * | LEFT           | SIDE         |    0     |  ( 1,-1)  |  θ               |     -      |
 * | LEFT           | TOP          |    0     |  ( 1,-1)  |  90 - θ          |     +      |
 * +----------------+--------------+----------+-----------+------------------+------------+
 * | RIGHT          | SIDE         |    1     |  (-1,-1)  |  90 - θ          |     +      |
 * | RIGHT          | TOP          |    1     |  (-1,-1)  |  θ               |     -      |
 * +----------------+--------------+----------+-----------+------------------+------------+
 * | RIGHT          | SIDE         |    2     |  (-1, 1)  |  θ               |     -      |
 * | RIGHT          | TOP          |    2     |  (-1, 1)  |  90 - θ          |     +      |
 * +----------------+--------------+----------+-----------+------------------+------------+
 * | LEFT           | SIDE         |    3     |  ( 1, 1)  |  90 - θ          |     +      |
 * | LEFT           | TOP          |    3     |  ( 1, 1)  |  θ               |     -      |
 * +----------------+--------------+----------+-----------+------------------+------------+
 */
void update_bounce_angle(ball_t *ball, enum CollisionType collision_type) {
    int q = ball->angle / 90;
    int normalized_angle = ball->angle %90;
    int mirrored_angle = (ball->angle+180) %360;
    if (q%2==0) {
        if (collision_type==DIAGONAL) {
            ball->angle = mirrored_angle;
        } else if (collision_type==SIDE) {
            ball->angle = (mirrored_angle - normalized_angle*2 +360) %360;
        } else if (collision_type==TOP) {
            ball->angle = (mirrored_angle + ((90-normalized_angle)*2)) %360;
        }

    } else {
        if (collision_type==DIAGONAL) {
            ball->angle = mirrored_angle;
        } else if (collision_type==SIDE) {
            ball->angle = (mirrored_angle + ((90-normalized_angle)*2)) %360;
        } else if (collision_type==TOP) {
            ball->angle = (mirrored_angle - normalized_angle*2 + 360) %360;
        }
    }
}

int travel_ball(ball_t *ball) {
    // breakout slider reflection
    if (detect_slider_collision(ball)) {
        int hit = ball->c - slider.start_x;
        if (hit < 0) hit = 0;
        if (hit > slider.length-1) hit = slider.length-1;

        int a = 150 - (hit * 120) / (slider.length - 1);   // left edge 150 → right edge 30
        if (a == 90) a = (ball->angle / 90 == 3) ? 75 : 105;
        a += rand() % 11 - 5;   // ±5° nudge so balls hitting the same spot don't merge
        ball->angle = a;

    } else {
        collide_info_t collide_info[3] = {{}, {}, {}};
        enum CollisionType collision_type = detect_bounced_surface(ball, collide_info);

        if (collision_type!=NONE) {
            // first cell actually hit; off the board counts as the outer wall
            int i = 0;
            while (!collide_info[i].collide) i++;
            int r = collide_info[i].r, c = collide_info[i].c;
            int hit_wall = r<0 || r>H-1 || c<0 || c>W-1 || screen[r][c].type==WL.type;

            if (hit_wall) {
                update_bounce_angle(ball, collision_type);
            } else {
                int hp = screen[r][c].health;
                int dmg = hp < ball->bounce_tolerance ? hp : ball->bounce_tolerance;
                for (int k=0;k<dmg;k++) update_board(collide_info);
                ball->bounce_tolerance -= dmg;
                if (ball->bounce_tolerance == 0) {
                    update_bounce_angle(ball, collision_type);
                    ball->bounce_tolerance = ball->penetration;
                }
            }
        }
    }

    double y_actl = ball->y, x_actl = ball->x;
    calculate_next_pos(ball->angle, ball->speed, &y_actl, &x_actl);

    int r_actl = round(y_actl), c_actl = round(x_actl);
    ball->y = y_actl;
    ball->x = x_actl;
    ball->r = r_actl;
    ball->c = c_actl;
    return 1;
}

// prefer to break side, then top, then diagonal
void update_board(collide_info_t collide_info[]) {
    for (int i=0;i<3;i++) {
        int r = collide_info[i].r, c = collide_info[i].c;
        if (collide_info[i].collide==1) {
            if (r<0 || r>H-1 || c<0 || c>W-1) return; 
            else {
                if (screen[r][c].type!=E.type) play_sound(SFX_BREAK);
                update_cell(&screen[r][c]);
            }
            break;
        }
    }
}

void *get_input(void *arg) {
    int c;
    while ((c = getchar()) != EOF) {
        if (c == '\033') {
            if (getchar() != '[') continue;
            int k = getchar();
            if (k == '<') {  
                static int last_x = -1;
                int b, x, y; char end;
                if (scanf("%d;%d;%d%c", &b, &x, &y, &end) != 4) continue;
                int dx = (last_x < 0) ? 0 : x - last_x;
                last_x = x;
                if (dx < 0) c = 'a';
                else if (dx > 0) c = 'd';
                else continue;
            }
            else if (k == 'C') c = 'd';
            else if (k == 'D') c = 'a';
            else continue;
        }
        switch (c) {
            case '0' ... '9':
            case 'a':
            case 'd':
                atomic_store(&user_input, c);
                break;
            case 'q':
            case 'z':
                atomic_store(&user_input, c);
            default: break;  
        }
    }
    return NULL;
}