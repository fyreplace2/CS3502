#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/wait.h>

int main(void) {
	int pipefd[2];
	pid_t pid;
	char buffer[100];
	const char *message = "Hello from parent!";


	if (pipe(pipefd) == -1) {
		perror("pipe");
		return 1;
		}

	pid = fork();
	if (pid < 0) {
		perror("fork");
		return 1;
	}

	if(pid == 0) {
		close(pipefd[1]);

		ssize_t n = read(pipefd[0], buffer, sizeof(buffer) - 1);
		if (n < 0) {
			perror("read");
			close(pipefd[0]);
			return 1;
			}

		buffer[n] = '\0';
		printf("Child received: %s\n", buffer);

		close(pipefd[0]);
		return 0;
	} else {

		close(pipefd[0]);

		if (write(pipefd[1], message, strlen(message) + 1) <0) {
			perror("write");
			close(pipefd[1]);
			return 1;
		}

		close(pipefd[1]);
		wait(NULL);
		return 0;
		}
	}

