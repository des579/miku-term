/* 
 *     miku is a terminal for Linux that is created and used purely for fun
 *     Copyright (C) 2026  Valentyn Konovalyk
 * 
 *     This program is free software; you can redistribute it and/or modify
 *     it under the terms of the GNU General Public License as published by
 *     the Free Software Foundation; either version 2 of the License, or
 *     (at your option) any later version.
 * 
 *     This program is distributed in the hope that it will be useful,
 *     but WITHOUT ANY WARRANTY; without even the implied warranty of
 *     MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *     GNU General Public License for more details.
 * 
 *     You should have received a copy of the GNU General Public License along
 *     with this program; if not, write to the Free Software Foundation, Inc.,
 *     51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.
 */ 

#define _POSIX_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <signal.h>
#include <linux/limits.h>
#include <sys/wait.h>

#define BUFFER_SIZE 256

#define ERROR_WRONG_VARS -100
#define ERROR_SYSCALL_EXECUTE -101

char* PATH;

int try_execute(char* commandpath, char** argv, char** envp);

void siguser1(int signal);

int main(int argc, char** argv, char** envp) {
    PATH = getenv("PATH");


    write(1, "\e[H\e[0J", 7);

    char buffer[BUFFER_SIZE];
    int bytes_read;
    while (1) {
        write(1, " # ", 3);

        bytes_read = read(0, buffer, BUFFER_SIZE);
        if (bytes_read == 2 && buffer[0] == 'q')
            break;

        char* ptr = strchr(buffer, '\n');
        if (ptr)
            ptr[0] = '\0';

        int execute_res = try_execute(buffer, NULL, NULL);
        if (execute_res > 0) // parent
            waitpid(execute_res, NULL, 0);
        else if (execute_res == ERROR_SYSCALL_EXECUTE)
            exit(1);
    }

    return 0;
}

int try_execute(char* commandpath, char** argv, char** envp) {
    if (commandpath == NULL) return ERROR_WRONG_VARS;

    int id = fork();
    if (id != 0) // parent
        return id;

    // child
    if ((commandpath[0] == '.' && commandpath[1] == '/') || commandpath[0] == '/') {
        // for ./path/to/program or /abspath/program
        execve(commandpath, argv, envp);
        return ERROR_SYSCALL_EXECUTE;
    }

    // else
    char* nextpath = strtok(PATH, ":");
    do {
        char path[PATH_MAX * 2];
        path[0] = '\0';

        strcat(path, nextpath);
        strcat(path, "/\0");
        strcat(path, commandpath);
//         printf("trying to execute: %s\n", path);
        execve(path, argv, envp);
        nextpath = strtok(NULL, ":");
    } while (nextpath != NULL);


    return ERROR_SYSCALL_EXECUTE;
}



