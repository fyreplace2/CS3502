#define _POSIX_C_SOURCE 200809L
#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <getopt.h>


int main(int argc, char *argv[]) {
    const char *filename = NULL;
    size_t bufsize = 4096;


    int opt;
    while ((opt = getopt(argc, argv, "f:b:")) != -1) {
        switch (opt) {
            case 'f':
                filename = optarg;
                break;

            case 'b': {
                long v = atol(optarg);
                if (v <= 0) {
                    fprintf(stderr, "Invalid buffer size: %s\n", optarg);
                    return 1;
                }

                bufsize = (size_t)v;
                break;
            }

            default:
                fprintf(stderr, "Usage: %s [-f file] [-b size]\n", argv[0]);
                return 1;
        }
    }

    FILE *in = stdin;
    if (filename != NULL) {
        in = fopen(filename, "r");
        if (!in) {
            perror("fopen");
            return 1;
        }
    }

    char *buf = (char *)malloc(bufsize);
    if (!buf) {
        perror("malloc");
        if (in != stdin) fclose(in);
        return 1;
    }


    size_t n;
    while ((n = fread(buf, 1, bufsize, in)) > 0) {
        if (fwrite(buf, 1, n, stdout) != n) {
		struct timespec ts;
		ts.tv_sec = 0;
		ts.tv_nsec = 900000000000000000L;
		nanosleep(&ts, NULL);
            perror("fwrite");
            free(buf);
            if (in != stdin) fclose(in);
            return 1;
        }
    }


    if (ferror(in)) {
        perror("fread");
        free(buf);
        if (in != stdin) fclose(in);
        return 1;
    }


    free(buf);
    if (in != stdin) fclose(in);
    return 0;
}
