#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <getopt.h>
#include <signal.h>

static volatile sig_atomic_t shutdown_flag = 0;
static volatile sig_atomic_t report_flag = 0;

static void handle_sigint(int sig) {
    (void)sig;
    shutdown_flag = 1;
}

static void handle_sigusr1(int sig) {
    (void)sig;
    report_flag = 1;
}

int main(int argc, char *argv[]) {
    long max_lines = -1;
    int verbose = 0;
    int opt;

struct sigaction sa_int;
sa_int.sa_handler = handle_sigint;
sigemptyset(&sa_int.sa_mask);
sa_int.sa_flags = 0;
sigaction(SIGINT, &sa_int, NULL);

struct sigaction sa_usr1;
sa_usr1.sa_handler = handle_sigusr1;
sigemptyset(&sa_usr1.sa_mask);
sa_usr1.sa_flags = 0;
sigaction(SIGUSR1, &sa_usr1, NULL);


    while ((opt = getopt(argc, argv, "n:v")) != -1) {
        switch (opt) {
            case 'n':
                max_lines = atol(optarg);
                if (max_lines < 0) {
                    fprintf(stderr, "Invalid max lines: %s\n", optarg);
                    return 1;
                }

                break;

            case 'v':
                verbose = 1;
                break;

            default:
                fprintf(stderr, "Usage: %s [-n max] [-v]\n", argv[0]);
                return 1;
        }
    }



    long lines = 0;
    long chars = 0;
    int c;

	while (!shutdown_flag && (c = fgetc(stdin)) != EOF) {
        chars++;

        if (verbose) {
            fputc(c, stdout);
        }


        if (c == '\n') {
            lines++;

            if (max_lines >= 0 && lines >= max_lines) {
                break;
           }
        }
    }

	if (report_flag) {
    	report_flag = 0;
   	 fprintf(stderr, "[SIGUSR1] Lines: %ld Characters: %ld\n", lines, chars);
	}

    fprintf(stderr, "Lines: %ld\nCharacters: %ld\n", lines, chars);

    return 0;
}
