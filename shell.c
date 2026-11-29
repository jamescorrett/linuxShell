#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>

int main(void)
{
    char input[256];

    while (1)
    {
        char current_dir[1024];

        if (getcwd(current_dir, sizeof(current_dir)) != NULL)
        {
            printf("%s$ ", current_dir);
        }
        else
        {
            perror("getcwd");
            printf("shell$ ");
        }

        fflush(stdout);

        if (fgets(input, sizeof(input), stdin) == NULL)
        {
            if (ferror(stdin))
            {
                perror("fgets");
            }
            break;
        }

        if (strchr(input, '\n') == NULL && !feof(stdin))
        {
            int character;

            while ((character = getchar()) != '\n' && character != EOF)
            {
            }

            fprintf(stderr, "Input too long\n");
            continue;
        }

        char *args[64];
        int arg_count = 0;
        char *token = strtok(input, " \n\t");

        while (token != NULL && arg_count < 63)
        {
            args[arg_count] = token;
            arg_count++;
            token = strtok(NULL, " \n\t");
        }

        args[arg_count] = NULL;

        if (token != NULL)
        {
            fprintf(stderr, "Too many arguments\n");
            continue;
        }

        if (arg_count == 0)
        {
            continue;
        }

        int pipe_index = -1;
        int pipe_count = 0;

        for (int index = 0; index < arg_count; index++)
        {
            if (strcmp(args[index], "|") == 0)
            {
                pipe_index = index;
                pipe_count++;
            }
        }

        if (pipe_count > 1)
        {
            fprintf(stderr, "Only one pipe supported\n");
            continue;
        }

        if (pipe_index != -1)
        {
            if (pipe_index == 0 || pipe_index == arg_count - 1)
            {
                fprintf(stderr, "Invalid pipe command\n");
                continue;
            }

            args[pipe_index] = NULL;

            char **left_args = args;
            char **right_args = &args[pipe_index + 1];

            if (strchr(left_args[0], '/') != NULL ||
                strchr(right_args[0], '/') != NULL)
            {
                fprintf(stderr, "Invalid command\n");
                continue;
            }

            if (strcmp(left_args[0], "cd") == 0 ||
                strcmp(left_args[0], "exit") == 0 ||
                strcmp(right_args[0], "cd") == 0 ||
                strcmp(right_args[0], "exit") == 0)
            {
                fprintf(stderr, "Built-ins not supported in pipes\n");
                continue;
            }

            char left_path[512];
            char right_path[512];

            snprintf(left_path, sizeof(left_path),
                     "/usr/bin/%s", left_args[0]);

            snprintf(right_path, sizeof(right_path),
                     "/usr/bin/%s", right_args[0]);

            int pipe_fds[2];

            if (pipe(pipe_fds) == -1)
            {
                perror("pipe");
                continue;
            }

            pid_t left_pid = fork();

            if (left_pid == -1)
            {
                perror("fork");
                close(pipe_fds[0]);
                close(pipe_fds[1]);
                continue;
            }

            if (left_pid == 0)
            {
                if (dup2(pipe_fds[1], STDOUT_FILENO) == -1)
                {
                    perror("dup2");
                    _exit(EXIT_FAILURE);
                }

                close(pipe_fds[0]);
                close(pipe_fds[1]);

                execv(left_path, left_args);
                perror("execv");
                _exit(EXIT_FAILURE);
            }

            pid_t right_pid = fork();

            if (right_pid == -1)
            {
                perror("fork");
                close(pipe_fds[0]);
                close(pipe_fds[1]);

                if (waitpid(left_pid, NULL, 0) == -1)
                {
                    perror("waitpid");
                }

                continue;
            }

            if (right_pid == 0)
            {
                if (dup2(pipe_fds[0], STDIN_FILENO) == -1)
                {
                    perror("dup2");
                    _exit(EXIT_FAILURE);
                }

                close(pipe_fds[0]);
                close(pipe_fds[1]);

                execv(right_path, right_args);
                perror("execv");
                _exit(EXIT_FAILURE);
            }

            close(pipe_fds[0]);
            close(pipe_fds[1]);

            if (waitpid(left_pid, NULL, 0) == -1)
            {
                perror("waitpid");
            }

            if (waitpid(right_pid, NULL, 0) == -1)
            {
                perror("waitpid");
            }

            continue;
        }

        if (strcmp(args[0], "exit") == 0)
        {
            break;
        }

        if (strcmp(args[0], "cd") == 0)
        {
            char *directory = args[1];

            if (directory == NULL)
            {
                directory = getenv("HOME");
            }

            if (directory == NULL)
            {
                fprintf(stderr, "cd: HOME not set\n");
            }
            else if (chdir(directory) == -1)
            {
                perror("cd");
            }

            continue;
        }

        if (strchr(args[0], '/') != NULL)
        {
            fprintf(stderr, "Invalid command\n");
            continue;
        }

        char command_path[512];

        snprintf(command_path, sizeof(command_path),
                 "/usr/bin/%s", args[0]);

        pid_t child_pid = fork();

        if (child_pid == -1)
        {
            perror("fork");
        }
        else if (child_pid == 0)
        {
            execv(command_path, args);
            perror("execv");
            _exit(EXIT_FAILURE);
        }
        else if (waitpid(child_pid, NULL, 0) == -1)
        {
            perror("waitpid");
        }
    }

    return 0;
}