#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <unistd.h>
#include <sys/wait.h>
#include <stdbool.h>
#include <sys/stat.h>
#include <fcntl.h>


typedef struct {
    char **first_command; 
    char **second_command; 
    bool background;
} Parts;


char* getPath() {
    char *buffer = getcwd(NULL, 0);
    if(buffer == NULL) {
        perror("Chemin non trouvé.\n");
    }
    return buffer;
}

char* readLine() {
    char *line = NULL;
    size_t buffer_size =0;
    if (getline(&line, &buffer_size, stdin) == -1) {
        return NULL;
    }
    return line;
}

char** parseLine(char *line) {
    char **arguments = malloc(64 * sizeof(char*));
    int i = 0;
    const char *separators = " \n\t\r";
    char * strToken = strtok(line, separators);
    while(strToken != NULL && i < 63) {
        arguments[i] =strToken;
        i++;
        strToken = strtok(NULL, separators);
    }
    arguments[i] = NULL;
    return arguments;
}


void handlerSigchld(int n){
    while(waitpid(-1,NULL,WNOHANG)>0);
}

void handleRedirect(char **command_chunk) {
    int file;
    for(int i = 0; command_chunk[i] != NULL; i++) {
        if(strcmp(command_chunk[i], ">") == 0) {
            file = open(command_chunk[i+1], O_WRONLY | O_CREAT | O_TRUNC, 0644);
            dup2(file, STDOUT_FILENO);
            close(file);
            command_chunk[i] = NULL;
            i++;
        }
        if(strcmp(command_chunk[i], "<") == 0) {
            file = open(command_chunk[i+1], O_RDONLY);
            dup2(file, STDIN_FILENO);
            close(file);
            command_chunk[i] = NULL;
            i++;
        }
        if(strcmp(command_chunk[i], ">>") == 0) {
            file = open(command_chunk[i+1], O_WRONLY | O_CREAT | O_APPEND, 0644);
            dup2(file, STDOUT_FILENO);
            close(file);
            command_chunk[i] = NULL;
            i++;
        }    
    }
}

int executeSimpleCommand(Parts parts) {
    bool is_bg = parts.background;
    pid_t t = fork();
    
    if (t == 0) {
        struct sigaction act_int_child = {0};
        act_int_child.sa_handler = SIG_DFL;
        sigaction(SIGINT, &act_int_child, NULL);
        handleRedirect(parts.first_command);
        if (execvp(parts.first_command[0], parts.first_command) == -1) {
            perror(parts.first_command[0]);
            exit(1);
        }
    } else {
        if(is_bg) {
            setpgid(t,t);
        } else {
            wait(NULL);
        }
    }
    return 1; 
}

int executePipedCommand(Parts parts) {
    int tube[2];
    if (pipe(tube) == -1) {
        perror("pipe");
        return 1;
    }

    pid_t one = fork();
    if (one == 0) {
        close(tube[0]);
        dup2(tube[1], STDOUT_FILENO);
        close(tube[1]);
        struct sigaction act_int_child = {0};
        act_int_child.sa_handler = SIG_DFL;
        sigaction(SIGINT, &act_int_child, NULL);
        handleRedirect(parts.first_command);
        if (execvp(parts.first_command[0], parts.first_command) == -1) {
            perror(parts.first_command[0]);
            exit(1);
        }
    }

    bool is_bg = parts.background;
    pid_t two = fork();
    if (two == 0) {
        close(tube[1]); 
        dup2(tube[0], STDIN_FILENO);
        close(tube[0]);
        struct sigaction act_int_child = {0};
        act_int_child.sa_handler = SIG_DFL;
        sigaction(SIGINT, &act_int_child, NULL);
        handleRedirect(parts.second_command);
        if (execvp(parts.second_command[0], parts.second_command) == -1) {
            perror(parts.second_command[0]);
            exit(1);
        }
    }
    close(tube[0]);
    close(tube[1]);
    if(is_bg) {
        setpgid(one,one);
        setpgid(two,one);
    } else {
        waitpid(one, NULL, 0);
        waitpid(two, NULL, 0);
    }
    return 1; 
}

int executeCommand(Parts parts) {
    if (parts.first_command[0] == NULL) {
        return 1; 
    }

    if (strcmp(parts.first_command[0], "exit") == 0) {
        return 0; 
    }

    if (strcmp(parts.first_command[0], "cd") == 0) {
        if (parts.first_command[1] == NULL) {
            char *home_dir = getenv("HOME");
            if (home_dir == NULL) {
                perror("Impossible de trouver HOME");
            } else if (chdir(home_dir) != 0) {
                perror("Impossible d'aller à HOME");
            }
        } else {
            if (chdir(parts.first_command[1]) != 0) {
                perror(parts.first_command[1]);
            }
        }
        return 1;
    }

    if(parts.second_command == NULL) {
        return executeSimpleCommand(parts);
    } else {
        return executePipedCommand(parts);
    }
}

Parts analyzeCommand(char **command) {
    Parts what_needs_to_be_done = {0};
    what_needs_to_be_done.first_command = command;
    for(int i = 0; command[i] != NULL; i++) {
        if(strcmp(command[i], "|") == 0) {
            what_needs_to_be_done.second_command = &command[i+1];
            command[i] = NULL;
        }
        else if(strcmp(command[i], "&") == 0) {
            what_needs_to_be_done.background = true;
            command[i] = NULL;
        }
    }
    return what_needs_to_be_done;
}

int main(void) {
    struct sigaction act={0};
    act.sa_handler = handlerSigchld;
    sigemptyset(&act.sa_mask);
    act.sa_flags = SA_RESTART;
    sigaction(SIGCHLD,&act,NULL);

    struct sigaction act_int = {0};
    act_int.sa_handler = SIG_IGN; 
    sigaction(SIGINT, &act_int, NULL);

    int status = 1;
    while (status) {
        char *path = getPath();
        printf("%s> ", path);
        
        char *line = readLine();
        char **command = parseLine(line);

        Parts parts = analyzeCommand(command); 
        status = executeCommand(parts);

        free(line);
        free(command);
        free(path);
    }
}