#include <stdio.h>
#include <stdlib.h>  
#include "shapes.h"

int I_mat[4][4] = {
    {0,0,0,0},
    {1,1,1,1},
    {0,0,0,0},
    {0,0,0,0}
};

int O_mat[2][2] = {
    {1,1},
    {1,1}
};

int T_mat[3][3] = {
    {1,1,1},
    {0,1,0},
    {0,0,0}
};
int L_mat[3][3] = {
    {0,1,0},
    {0,1,0},
    {0,1,1}
};

int J_mat[3][3] = {
    {0,1,0},
    {0,1,0},
    {1,1,0}
};

int S_mat[3][3] = {
    {0,1,1},
    {1,1,0},
    {0,0,0}
};

int Z_mat[3][3] = {
    {1,1,0},
    {0,1,1},
    {0,0,0}
};

int init_shape(shape_t *shape, enum Shapes shape_type) {
    int m, n;

    switch (shape_type) {
        case I: m = 4; n = 4; break;
        case O: m = 2; n = 2; break;
        case T: m = 3; n = 3; break;
        case L: m = 3; n = 3; break;
        case J: m = 3; n = 3; break;
        case S: m = 3; n = 3; break;
        case Z: m = 3; n = 3; break;
        default: return 1;
    }

    int (*tmp_mat)[n];

    switch (shape_type) {
        case I: tmp_mat = I_mat; break;
        case O: tmp_mat = O_mat; break;
        case T: tmp_mat = T_mat; break;
        case L: tmp_mat = L_mat; break;
        case J: tmp_mat = J_mat; break;
        case S: tmp_mat = S_mat; break;
        case Z: tmp_mat = Z_mat; break;
        default: return 1;
    }

    int **new_mat = (int**) malloc(sizeof(int *)*m);

    if (new_mat == NULL) {
        return -1;
    }

    for (int i=0; i<m; i++) {
        int *new_row = (int*) malloc(sizeof(int)*n);
        if (new_row == NULL) {
            return -1;
        }

        new_mat[i] = new_row;
        for (int j=0; j<n;j++) {
            new_mat[i][j] = tmp_mat[i][j];
        }
    }

    shape->mat = new_mat;
    shape->height = m;
    shape->width = n;
    shape->shape_type = shape_type;
    printf("\033[2J\033[H");
    for (int i = 0 ; i<shape->height; i++) {
        for (int j = 0; j<shape->width; j++) {
            if (shape->mat[i][j] == 0) {
                printf("  ");
            } else {
                printf("██");
            }
        }
        printf("\n");
    }
    printf("\n\nPress q to exit, and r to rotate\n");

    return 1;
}

int rotate(shape_t *shape) {
    int status = 1;
    int m = shape->height, n= shape->width;
    int **old_mat = shape->mat;
    int **new_mat = (int**) malloc(sizeof(int *)*n);
    if (new_mat == NULL) {
        status = -1;
        goto cleanup;
    }


    for (int i=0;i<n;i++) {
        int *new_row = (int*) malloc(sizeof(int)*m);
        if (new_row == NULL) {
            status = -1;
            goto cleanup;
        }
        
        new_mat[i] = new_row;
    }

    for (int i = 0; i < m; i++) {
        for (int j = 0; j < n; j++) {
            new_mat[j][m-i-1] = old_mat[i][j];
        }
    }
    shape->mat = new_mat;

    cleanup:
        for (int i=0; i<m; i++) {
            free(old_mat[i]);
        }
        free(old_mat);
    
    return status;
}
