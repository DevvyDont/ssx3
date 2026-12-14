// Round L1a (notes/launcher/DESIGN.md 1.1 rule 4): host/plat/logfile.c's scrub on the shared vectors
// (scrub_vectors.txt), which the launcher's LogScrub passes too. Built by launcher/build.sh scrub for Linux and, with
// llvm-mingw, for Windows (logfile.c's _WIN32 rule: either case, either slash).
//   scrub_check VECTORS linux|windows      exit 0 when every line gives its expected result
#include "logfile.h"

#include <stdio.h>
#include <string.h>

int main(int argc, char** argv)
{
    char line[4096], out[4096];
    int lines = 0, failed = 0, col;
    FILE* f;
    if (argc != 3 || (strcmp(argv[2], "linux") && strcmp(argv[2], "windows")))
        return fprintf(stderr, "usage: scrub_check VECTORS linux|windows\n"), 2;
    col = strcmp(argv[2], "windows") ? 3 : 2;
    f = fopen(argv[1], "rb");
    if (!f)
        return fprintf(stderr, "scrub_check: can't open %s\n", argv[1]), 2;
    while (fgets(line, sizeof line, f)) {
        char* field[5] = {0};
        int n = 0;
        line[strcspn(line, "\r\n")] = 0;
        if (!line[0] || line[0] == '#')
            continue;
        for (char* p = line; n < 5;) {
            field[n++] = p;
            p = strchr(p, '\t');
            if (!p)
                break;
            *p++ = 0;
        }
        if (n == 3 && !strcmp(field[0], "needle")) {
            PlatLogScrubAdd(field[1], field[2]);
        } else if (n == 4 && !strcmp(field[0], "line")) {
            lines++;
            PlatLogScrub(field[1], out, (int)sizeof out);
            if (strcmp(out, field[col])) {
                failed++;
                printf("FAIL [%s]\n  got  [%s]\n  want [%s]\n", field[1], out, field[col]);
            }
        } else {
            return fprintf(stderr, "scrub_check: a malformed line: %s\n", line), 2;
        }
    }
    fclose(f);
    printf("scrub_check (%s rule, host/plat/logfile.c): %d lines, %d failed\n", argv[2], lines, failed);
    return failed || !lines;
}
