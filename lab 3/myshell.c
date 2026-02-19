#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <string.h>
#include <ctype.h>
#include <fcntl.h>
#include <errno.h>

#define MAX_LINE 1024
#define MAX_TOKENS 64

//Global variables
char *input_file = NULL;
char *output_file = NULL;
int append_mode = 0;
//Parse user input into argv
int parse_line(char *line, char *argv[]) {
    //argument counter
    int argc = 0;  
    int i = 0;
    int len = strlen(line);
    //Reset redirection
    input_file = NULL;
    output_file = NULL;
    append_mode = 0;

    while (i < len) {
        //Skip whitespace
        while (i < len && isspace((unsigned char)line[i]))
            i++;
        if (i >= len)
            break;
        //Input redirection
        if (line[i] == '<') {
            i++;
            while (i < len && isspace((unsigned char)line[i])) i++;
            input_file = &line[i];
            while (i < len && !isspace((unsigned char)line[i])) i++;
            if (i < len) line[i++] = '\0';
            continue;
        }
        //output redirection
        if (line[i] == '>') {
            i++;
            if (line[i] == '>') {
                //append
                append_mode = 1;
                i++;
            } else {
                //overwrite 
                append_mode = 0;
            }
            while (i < len && isspace((unsigned char)line[i])) i++;
            output_file = &line[i];
            while (i < len && !isspace((unsigned char)line[i])) i++;
            if (i < len) line[i++] = '\0';
            continue;
        }
        //Handle quotes
        if (line[i] == '"') {
            i++;
            argv[argc++] = &line[i];
            while (i < len && line[i] != '"') i++;
            if (i < len) line[i++] = '\0';
            continue;
        }
        argv[argc++] = &line[i];
        while (i < len && !isspace((unsigned char)line[i]) &&
               line[i] != '<' && line[i] != '>')
            i++;
        if (i < len) line[i++] = '\0';
    }
    argv[argc] = NULL;
    return argc;
}
//Execute external command
void execute_command(char *argv[]) {
    //create child process
    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
        return;
    }
    //child process
    if (pid == 0) {  
        //input redirection
        if (input_file) {
            int fd = open(input_file, O_RDONLY);
            if (fd < 0) {
                perror("input file");
                exit(1);
            }
            dup2(fd, STDIN_FILENO);
            close(fd);
        }
        //output redirection
        if (output_file) {
            int flags = O_WRONLY | O_CREAT;
            //append to file
            if (append_mode)
                flags |= O_APPEND;
            else
                //overwrite file
                flags |= O_TRUNC;

            int fd = open(output_file, flags, 0644);
            if (fd < 0) {
                perror("output file");
                exit(1);
            }
            dup2(fd, STDOUT_FILENO);
            close(fd);
        }
        //Execute command
        execvp(argv[0], argv);
        perror("execvp");
        exit(1);
    }
    waitpid(pid, NULL, 0);
}
//Main
int main() {
    char line[MAX_LINE];
    char *argv[MAX_TOKENS];
    while (1) {
        printf("myshell> ");
        fflush(stdout);
        if (!fgets(line, sizeof(line), stdin))
            break;
        line[strcspn(line, "\n")] = 0;
        int argc = parse_line(line, argv);
        if (argc == 0)
            continue;
        if (strcmp(argv[0], "exit") == 0) {
            break;
        }
        if (strcmp(argv[0], "cd") == 0) {
            if (argc == 1) {
                char *home = getenv("HOME");
                if (home)
                    chdir(home);
            } else {
                if (chdir(argv[1]) != 0)
                    perror("cd");
            }
            continue;
        }
        execute_command(argv);
    }
    printf("\nGoodbye!\n");
    return 0;
}

