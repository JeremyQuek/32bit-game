#include <stdio.h>
#include <stdlib.h>  
#include "shapes.h"

// int convention:
// boolean -> 0: F, 1: T
// status -> -1: Fail, 1: Ok

int print_to_screen() {
    shape_t shape;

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
        break;
    }

    fflush(stdout);
    char input2;
    int resume = 1;

    while (1) {
        printf("\033[2J\033[H");

        for (int i = 0; i < shape.height; i++) {
            for (int j = 0; j < shape.width; j++) {
                printf("%s", shape.mat[i][j] ? "██" : "  ");
            }
            printf("\n");
        }

        printf("\n\nPress q to exit, r to rotate, and z to return\n");

        scanf(" %c", &input2);

        if (input2 == 'z') break;
        if (input2 == 'q') {
            resume = 0;
            goto cleanup;
        }
        if (input2 == 'r') {
            if (rotate(&shape)!=1) {
                printf("\nError allocating memory for rotation\n");
                resume = 0;
                goto cleanup;
            }
        }
        fflush(stdout);
    }

    cleanup:
        for (int i = 0; i < shape.height; i++) {
            free(shape.mat[i]);
        }
        free(shape.mat);

    return resume;
}

int main(int argc, char** argv){
    while (1) {
        int resume = print_to_screen();
        if (!resume) break;
    }
    return 0;
}