#include <stdio.h>

#define VERTEX_COUNT 7
#define COLOR_COUNT 4

/*
 * R[i][j] == 1 means region i+1 and region j+1 are adjacent.
 * Adjacent regions cannot use the same color.
 */
static int R[VERTEX_COUNT][VERTEX_COUNT] = {
    {0, 1, 1, 1, 1, 1, 0},
    {1, 0, 0, 0, 0, 1, 0},
    {1, 0, 0, 1, 1, 0, 0},
    {1, 0, 1, 0, 1, 1, 0},
    {1, 0, 1, 1, 0, 1, 0},
    {1, 1, 0, 1, 1, 0, 0},
    {0, 0, 0, 0, 0, 0, 0}
};

static const char *colorName[COLOR_COUNT + 1] = {
    "",
    "紫色",
    "黄色",
    "红色",
    "绿色"
};

static int color[VERTEX_COUNT];

static int canUseColor(int vertex, int c)
{
    int j;

    for (j = 0; j < VERTEX_COUNT; ++j) {
        if (R[vertex][j] == 1 && color[j] == c) {
            return 0;
        }
    }

    return 1;
}

static int colorMap(int vertex)
{
    int c;

    if (vertex == VERTEX_COUNT) {
        return 1;
    }

    for (c = 1; c <= COLOR_COUNT; ++c) {
        if (canUseColor(vertex, c)) {
            color[vertex] = c;

            if (colorMap(vertex + 1)) {
                return 1;
            }

            color[vertex] = 0;
        }
    }

    return 0;
}

int main(void)
{
    int i;

    if (!colorMap(0)) {
        printf("No solution with %d colors.\n", COLOR_COUNT);
        return 1;
    }

    printf("Map coloring result:\n");
    for (i = 0; i < VERTEX_COUNT; ++i) {
        printf("Region %d -> color %d (%s)\n", i + 1, color[i], colorName[color[i]]);
    }

    return 0;
}
