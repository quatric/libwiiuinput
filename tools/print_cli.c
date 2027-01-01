/*
 * The printing code on a PC, for testing without a Wii:
 *   print_cli find
 *   print_cli query <printer-ip> [port]
 *   print_cli mono|color <printer-ip> [port] [pwg|urf|pcl]
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "input_printer.h"
#include "../example/printtest/testpage.h"

int main(int argc, char **argv)
{
    PRN_Printer p[8];
    int n, rc;
    if (argc >= 2 && !strcmp(argv[1], "find")) {
        n = PRN_Discover(p, 8, 4000);
        for (int i = 0; i < n; i++)
            printf("%s  %s:%u/%s\n", p[i].name, p[i].ip, p[i].port, p[i].path);
        printf("%d printer(s)\n", n);
        return n > 0 ? 0 : 1;
    }
    if (argc < 3) {
        fprintf(stderr, "usage: %s find | query|mono|color <ip> [port] [pwg|urf|pcl]\n", argv[0]);
        return 2;
    }
    PRN_Init(&p[0], argv[2]);
    if (argc > 3 && atoi(argv[3])) p[0].port = atoi(argv[3]);
    rc = PRN_Query(&p[0]);
    printf("query %d (status %d): %s, color %d, %d dpi, formats%s%s%s\n", rc, PRN_LastStatus(), p[0].name, p[0].color,
           p[0].dpi, p[0].formats & PRN_FMT_PWG ? " pwg" : "", p[0].formats & PRN_FMT_URF ? " urf" : "",
           p[0].formats & PRN_FMT_PCL ? " pcl" : "");
    if (!strcmp(argv[1], "query")) return rc ? 1 : 0;
    PRN_Options o = {.color = !strcmp(argv[1], "color")};
    const char *f = argc > 4 ? argv[4] : "";
    o.format = !strcmp(f, "pwg")   ? PRN_FMT_PWG
               : !strcmp(f, "urf") ? PRN_FMT_URF
               : !strcmp(f, "pcl") ? PRN_FMT_PCL
                                   : PRN_FMT_AUTO;
    testpage_t t = {.color = o.color && (p[0].color || !p[0].formats)};
    PRN_PageSize(&p[0], &o, &t.w, &t.h);
    rc = PRN_Print(&p[0], &o, testpage_row, &t);
    printf("print %d (status %d)\n", rc, PRN_LastStatus());
    return rc ? 1 : 0;
}
