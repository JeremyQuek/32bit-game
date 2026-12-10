enum Shapes {
    I,
    O,
    T,
    L,
    J,
    S,
    Z
};

enum Colours {
    RED,
    GREEN,
    BLUE,
    YELLOW,
    ORANGE,
    PURPLE,
    WHITE,
    BLACk,
};

typedef struct shape {
    int **mat; 
    int height;
    int width;
    enum Colours colour;
    enum Shapes shape_type;
} shape_t;

int init_shape(shape_t *shape, enum Shapes shape_type);
int rotate(shape_t *shape);