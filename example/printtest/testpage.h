/* The test sheet: frame, title, color bars, gray ramp, one-dot lines. */
#ifndef PRINTTEST_TESTPAGE_H
#define PRINTTEST_TESTPAGE_H

#include <stdint.h>
#include <string.h>

typedef struct {
    int w, h, color;
} testpage_t;

/* 5x7 letters, one byte a row, only the ones the titles use */
static const struct {
    char c;
    uint8_t r[7];
} testfont[] = {
    {'A', {14, 17, 17, 31, 17, 17, 17}}, {'C', {14, 17, 16, 16, 16, 17, 14}}, {'E', {31, 16, 16, 30, 16, 16, 31}},
    {'I', {31, 4, 4, 4, 4, 4, 31}},      {'K', {17, 18, 20, 24, 20, 18, 17}}, {'L', {16, 16, 16, 16, 16, 16, 31}},
    {'N', {17, 25, 21, 19, 17, 17, 17}}, {'O', {14, 17, 17, 17, 17, 17, 14}}, {'P', {30, 17, 17, 30, 16, 16, 16}},
    {'R', {30, 17, 17, 30, 20, 18, 17}}, {'S', {15, 16, 16, 14, 1, 1, 30}},   {'T', {31, 4, 4, 4, 4, 4, 4}},
    {'W', {17, 17, 17, 21, 21, 27, 17}}, {'B', {30, 17, 17, 30, 17, 17, 30}}, {'D', {30, 17, 17, 17, 17, 17, 30}},
    {'H', {17, 17, 17, 31, 17, 17, 17}},
};

static int testtext(const char *s, int x, int y, int scale)
{
    if (y < 0 || y >= 7 * scale || x < 0 || x >= (int)strlen(s) * 6 * scale) return 0;
    int col = x / scale % 6;
    if (col == 5) return 0;
    for (unsigned i = 0; i < sizeof(testfont) / sizeof(testfont[0]); i++)
        if (testfont[i].c == s[x / (6 * scale)]) return testfont[i].r[y / scale] >> (4 - col) & 1;
    return 0;
}

static int testpage_row(void *user, int y, uint8_t *rgb, int width)
{
    static const uint8_t bars[8][3] = {{255, 0, 0},   {0, 255, 0},   {0, 0, 255},     {0, 255, 255},
                                       {255, 0, 255}, {255, 255, 0}, {128, 128, 128}, {0, 0, 0}};
    const testpage_t *t = user;
    int w = t->w, h = t->h, m = w / 12, inner = w - 2 * m, scale = w / 150;
    const char *title = t->color ? "WII COLOR PRINT TEST" : "WII BLACK PRINT TEST";

    memset(rgb, 255, (size_t)width * 3);
    for (int x = 0; x < width; x++) {
        uint8_t *d = rgb + x * 3;
        int in = x >= m && x < w - m, black = 0;
        if (testtext(title, x - m - 2 * scale, y - h / 12, scale)) black = 1;
        /* frame */
        if (in && ((y >= h / 24 && y < h / 24 + 4) || (y > h - h / 24 - 4 && y <= h - h / 24))) black = 1;
        if (y >= h / 24 && y <= h - h / 24 && ((x >= m - 4 && x < m) || (x >= w - m && x < w - m + 4))) black = 1;
        if (in && y >= h / 4 && y < h / 4 + h / 6) memcpy(d, bars[(x - m) * 8 / inner], 3);
        if (in && y >= h / 2 && y < h / 2 + h / 10) d[0] = d[1] = d[2] = (uint8_t)((x - m) * 255 / inner);
        if (in && y >= h * 2 / 3 && y < h * 2 / 3 + h / 10 && (x - m) % 3 == 0) black = 1;
        if (black) d[0] = d[1] = d[2] = 0;
    }
    return 0;
}

#endif
