#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <dirent.h>
#include <errno.h>

void search_directory(const char *directory_path)
{
    DIR *directory = opendir(directory_path);

    if (directory == NULL)
    {
        perror(directory_path);
        return;
    }

    struct dirent *entry;

    while (1)
    {
        errno = 0;
        entry = readdir(directory);

        if (entry == NULL)
        {
            if (errno != 0)
            {
                perror("readdir");
            }
            break;
        }

        char file_path[1024];
        int path_length = snprintf(file_path, sizeof(file_path),
                                   "%s/%s", directory_path, entry->d_name);

        if (path_length < 0 || path_length >= (int)sizeof(file_path))
        {
            fprintf(stderr, "Invalid or excessively long file path\n");
            continue;
        }

        struct stat file_info;

        if (stat(file_path, &file_info) == -1)
        {
            perror(file_path);
            continue;
        }

        if (S_ISREG(file_info.st_mode) &&
            (file_info.st_mode & S_IXUSR))
        {
            printf("%s\n", file_path);
        }
    }

    if (closedir(directory) == -1)
    {
        perror("closedir");
    }
}

int main(int argc, char *argv[])
{
    if (argc == 1)
    {
        search_directory(".");
    }
    else
    {
        for (int index = 1; index < argc; index++)
        {
            char *directory_path = strtok(argv[index], ":");

            while (directory_path != NULL)
            {
                search_directory(directory_path);
                directory_path = strtok(NULL, ":");
            }
        }
    }

    return 0;
}
