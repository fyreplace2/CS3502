#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/wait.h>

int main(void) {
    int p2c[2];
    int c2p[2];


    if (pipe(p2c) == -1) { perror("pipe p2c"); return 1; }
    if (pipe(c2p) == -1) { perror("pipe c2p"); return 1; }


    pid_t pid = fork();
    if (pid < 0) { perror("fork"); return 1; }

    if (pid == 0) {

        close(p2c[1]);
        close(c2p[0]); 

        char buf[200];
        ssize_t n = read(p2c[0], buf, sizeof(buf) - 1);

        if (n < 0) { perror("child read"); return 1; }
        buf[n] = '\0';

        printf("Child got: %s\n", buf);

        const char *reply = "Hello back from child!";

        if (write(c2p[1], reply, strlen(reply) + 1) < 0) {
            perror("child write");
            return 1;
        }

        close(p2c[0]);
        close(c2p[1]);
        return 0;

    } else {

        close(p2c[0]);
        close(c2p[1]);

        const char *msg = "Hello from parent (two-way)!";

        if (write(p2c[1], msg, strlen(msg) + 1) < 0) {
            perror("parent write");
            return 1;
        }

        close(p2c[1]); 

        char buf[200];
        ssize_t n = read(c2p[0], buf, sizeof(buf) - 1);

        if (n < 0) { perror("parent read"); return 1; }

        buf[n] = '\0';
        printf("Parent got: %s\n", buf);
        close(c2p[0]);

        wait(NULL);

        return 0;
    }
}
