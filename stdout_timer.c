#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>

/**
 * Runs another script/program provided in argv,
 * counts characters in stdout and kills the process after the specified limit.
 * Measures execution time.
 */
int main(int argc, char *argv[]) {
    if (argc < 3) {
        fprintf(stderr, "Usage: %s <limit> <command> [args...]\n", argv[0]);
        return 1;
    }

    long limit = atol(argv[1]);
    if (limit <= 0) {
        fprintf(stderr, "Invalid limit: %s\n", argv[1]);
        return 1;
    }

    int pipefd[2];
    if (pipe(pipefd) == -1) {
        perror("pipe");
        return 1;
    }

    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);

    pid_t pid = fork();
    if (pid == -1) {
        perror("fork");
        return 1;
    }

    if (pid == 0) {
        // Child process: Redirect stdout to the pipe write end
        close(pipefd[0]);
        if (dup2(pipefd[1], STDOUT_FILENO) == -1) {
            perror("dup2");
            exit(1);
        }
        close(pipefd[1]);

        // Execute the target script/program
        execvp(argv[2], &argv[2]);
        perror("execvp");
        exit(1);
    } else {
        // Parent process: Read from the pipe and count characters
        close(pipefd[1]);

        char buffer[4096];
        long total_count = 0;
        ssize_t n;

        while (total_count < limit && (n = read(pipefd[0], buffer, sizeof(buffer))) > 0) {
            long to_write = n;
            if (total_count + n > limit) {
                to_write = limit - total_count;
            }
            fwrite(buffer, 1, to_write, stdout);
            total_count += to_write;
            
            if (total_count >= limit) {
                break;
            }
        }

        if (total_count >= limit) {
            fprintf(stderr, "\n[Limit %ld reached, killing child process %d]\n", limit, pid);
            kill(pid, SIGTERM);
            // Wait slightly and force kill if still running
            usleep(100000); 
            kill(pid, SIGKILL);
        }

        close(pipefd[0]);
        int status;
        waitpid(pid, &status, 0);

        clock_gettime(CLOCK_MONOTONIC, &end);
        double elapsed = (end.tv_sec - start.tv_sec) * 1000.0 + (end.tv_nsec - start.tv_nsec) / 1000000.0;
        fprintf(stderr, "[Execution time: %.3f ms]\n", elapsed);
    }

    return 0;
}
