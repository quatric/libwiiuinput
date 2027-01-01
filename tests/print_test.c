/* host test of the page encoders and the IPP and mDNS readers */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "libinput_printer_enc.h"

static uint8_t got[1 << 20];
static size_t len;

static int sink(void *ctx, const void *d, size_t n)
{
    (void)ctx;
    assert(len + n <= sizeof(got));
    memcpy(got + len, d, n);
    len += n;
    return 0;
}

#define W 301
#define H 600

/* noise, long repeats and repeated lines, the awkward cases for run lengths */
static void pixel(int x, int y, uint8_t *d)
{
    int band = y % 300;
    for (int c = 0; c < 3; c++)
        d[c] = band < 10 ? (uint8_t)(x * 7 + y * 13 + c * 50 + x * x) : band < 20 ? (x / 150) * 90 : 255;
}

static int row(void *u, int page, int y, uint8_t *rgb, int w)
{
    (void)u;
    (void)page;
    for (int x = 0; x < w; x++)
        pixel(x, y, rgb + x * 3);
    return 0;
}

/* a decoder written from the format, not from the encoder */
static size_t check_raster(size_t i, int color)
{
    int bpp = color ? 3 : 1, y = 0;
    uint8_t line[W * 3];
    while (y < H) {
        int lines = got[i++] + 1, x = 0;
        while (x < W) {
            int b = got[i++], n;
            assert(b != 128);
            if (b < 128) {
                for (n = b + 1; n; n--, x++)
                    memcpy(line + x * bpp, got + i, bpp);
                i += bpp;
            } else {
                n = 257 - b;
                memcpy(line + x * bpp, got + i, (size_t)n * bpp);
                i += (size_t)n * bpp;
                x += n;
            }
        }
        assert(x == W);
        for (; lines; lines--, y++)
            for (x = 0; x < W; x++) {
                uint8_t want[3];
                pixel(x, y, want);
                if (!color) want[0] = (uint8_t)((77 * want[0] + 150 * want[1] + 29 * want[2]) >> 8);
                assert(!memcmp(line + x * bpp, want, bpp));
            }
    }
    assert(y == H);
    return i;
}

static int count(const char *s)
{
    size_t n = strlen(s);
    int c = 0;
    for (size_t i = 0; i + n <= len; i++)
        c += !memcmp(got + i, s, n);
    return c;
}

static int encode(int fmt, int color)
{
    len = 0;
    return prn_encode(fmt, color, PRN_LETTER, 300, W, H, 1, 1, row, NULL, sink, NULL);
}

int main(void)
{
    for (int color = 0; color < 2; color++) {
        assert(!encode(PRN_FMT_PWG, color));
        assert(!memcmp(got, "RaS2PwgRaster", 13));
        assert(check_raster(4 + 1796, color) == len);
        assert(!encode(PRN_FMT_URF, color));
        assert(!memcmp(got, "UNIRAST", 8));
        assert(check_raster(8 + 4 + 32, color) == len);
        assert(!encode(PRN_FMT_PCL, color));
        assert(count("\033*b38W") == H);
        assert(count("\033*b38V") == (color ? 2 * H : 0));
        assert(!memcmp(got + len - 7, "\033*rC\f\033E", 7));
    }
    assert(encode(8, 0) == PRN_ERR_FORMAT);

    /* two pages: one sync word, a header each */
    len = 0;
    assert(!prn_encode(PRN_FMT_PWG, 1, PRN_LETTER, 300, W, H, 1, 2, row, NULL, sink, NULL));
    size_t second = check_raster(4 + 1796, 1);
    assert(!memcmp(got + second, "PwgRaster", 9));
    assert(check_raster(second + 1796, 1) == len);
    len = 0;
    assert(!prn_encode(PRN_FMT_PCL, 0, PRN_LETTER, 300, W, H, 1, 2, row, NULL, sink, NULL));
    assert(count("\033*rC\f") == 2 && count("\033*b38W") == 2 * H);

    static const uint8_t reply[] = {2,    0,   0,   0,   0,   0,    0,   1,   4,   0x49, 0,   25,  'd', 'o', 'c', 'u',
                                    'm',  'e', 'n', 't', '-', 'f',  'o', 'r', 'm', 'a',  't', '-', 's', 'u', 'p', 'p',
                                    'o',  'r', 't', 'e', 'd', 0,    9,   'i', 'm', 'a',  'g', 'e', '/', 'u', 'r', 'f',
                                    0x49, 0,   0,   0,   16,  'i',  'm', 'a', 'g', 'e',  '/', 'p', 'w', 'g', '-', 'r',
                                    'a',  's', 't', 'e', 'r', 0x22, 0,   15,  'c', 'o',  'l', 'o', 'r', '-', 's', 'u',
                                    'p',  'p', 'o', 'r', 't', 'e',  'd', 0,   1,   1,    3};
    PRN_Printer p;
    int status = -1;
    PRN_Init(&p, "10.0.0.2");
    assert(!prn_ipp_parse(reply, sizeof(reply), &p, &status));
    assert(!status && p.color && p.formats == (PRN_FMT_PWG | PRN_FMT_URF));
    for (size_t n = 0; n < sizeof(reply); n++) /* cut short: an error, no overrun */
        assert(prn_ipp_parse(reply, n, &p, &status) == PRN_ERR_REPLY);

    static const uint8_t mdns[] = {0,    0,   0x84, 0,    0,   0,    0,   3,   0,   0,   0,   0,   4,   '_',  'i',
                                   'p',  'p', 4,    '_',  't', 'c',  'p', 5,   'l', 'o', 'c', 'a', 'l', 0,    0,
                                   12,   0,   1,    0,    0,   0,    9,   0,   6,   3,   'M', 'F', 'C', 0xc0, 12,
                                   0xc0, 39,  0,    33,   0,   1,    0,   0,   0,   9,   0,   8,   0,   0,    0,
                                   0,    2,   119,  0xc0, 12,  0xc0, 39,  0,   16,  0,   1,   0,   0,   0,    9,
                                   0,    13,  12,   'r',  'p', '=',  'i', 'p', 'p', '/', 'p', 'r', 'i', 'n',  't'};
    PRN_Printer found[2];
    assert(prn_mdns_parse(mdns, sizeof(mdns), "10.0.0.9", found, 0, 2) == 1);
    assert(!strcmp(found[0].name, "MFC") && found[0].port == 631 && !strcmp(found[0].path, "ipp/print"));
    assert(prn_mdns_parse(mdns, sizeof(mdns), "10.0.0.9", found, 1, 2) == 1);
    for (size_t n = 0; n < sizeof(mdns); n++)
        prn_mdns_parse(mdns, n, "10.0.0.9", found, 0, 2);
    /* the dialog's settings */
    static PRN_Dialog d;
    char t[80];
    PRN_DialogInit(&d, 3, 1);
    PRN_DialogText(&d, PRN_ITEM_PRINTER, t, sizeof(t));
    assert(!strcmp(t, "Printer: none found"));
    assert(PRN_DialogPrint(&d, NULL, NULL) == PRN_ERR_ARG);
    assert(PRN_DialogAdd(&d, "printer.local") == PRN_ERR_ARG);
    PRN_DialogChange(&d, PRN_ITEM_COLOR, 1);
    PRN_DialogText(&d, PRN_ITEM_COLOR, t, sizeof(t));
    assert(!strcmp(t, "Color: Black and white"));
    PRN_DialogChange(&d, PRN_ITEM_COPIES, -1);
    assert(d.options.copies == 20);
    PRN_DialogChange(&d, PRN_ITEM_COPIES, 1);
    assert(d.options.copies == 1);
    PRN_DialogChange(&d, PRN_ITEM_PAGES, 1);
    PRN_DialogText(&d, PRN_ITEM_PAGES, t, sizeof(t));
    assert(!strcmp(t, "Pages: current (2 of 3)"));
    PRN_DialogChange(&d, PRN_ITEM_PAPER, 1);
    int w, h;
    PRN_DialogPageSize(&d, &w, &h);
    assert(w == 2480 && h == 3507);
    puts("print tests passed");
    return 0;
}
