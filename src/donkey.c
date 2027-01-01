#define _GNU_SOURCE
#include "donkey.h"
#include <dirent.h>
#include <sched.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/un.h>
#include <sys/wait.h>
#include <string.h>
#include <unistd.h>

void errorhandler(const char *msg);
void getcrate(struct hashnode_s* crate);
int execcrate(struct hashnode_s* crate, char *dcmd);
enum COMMAND commandresolver(char *arg);
int sendcommands(struct commands_s *data);

int main(int argc, char *argv[]){
    struct hashnode_s crate;
    struct commands_s user_cmd;
    char *bashcmd = malloc(MAX_PATH_SIZE * 4);

    if(argc < 1){
        fprintf(stderr, "Usage: %s <child-hostname> <rootfs_path> <oldroot_path>\n", argv[0]);
        exit(EXIT_SUCCESS);
    }

    enum COMMAND cliopt = commandresolver(argv[1]);
    switch(cliopt){
        case CREATE:
        case RUN:
        case STOP:
        case START:
            memset(&user_cmd, 0, sizeof(user_cmd));
            user_cmd.cmd = cliopt;
            if(user_cmd.cmd == CREATE){
                strcpy(user_cmd.args.cratename, argv[3]);
                strcpy(user_cmd.args.imagename, argv[4]);
            }
            else{
                strcpy(user_cmd.args.cratename, argv[2]);
            }
            if(sendcommands(&user_cmd) != 0) errorhandler("Failed to execute the command, Make sure the request is valid");
            break;
        case RM:
            memset(&user_cmd, 0, sizeof(user_cmd));
            user_cmd.cmd = cliopt;
            strcpy(user_cmd.args.cratename, argv[2]);
            printf("[CASE] Given cmd %s and it's enum %d\n", argv[1], user_cmd.cmd);
            if(sendcommands(&user_cmd) != 0) errorhandler("Failed to execute the command, Make sure the request is valid");
            break;
        case EXEC:
            strcpy(bashcmd, argv[3]);
            execcrate(&crate, bashcmd);
            break;
        case PS:        // PS will dump all available crates until I fix it or add more commands/arguments
        case STOPD:
            memset(&user_cmd, 0, sizeof(user_cmd));
            user_cmd.cmd = cliopt;
            printf("[CASE] Given cmd %s and it's enum %d\n", argv[1], user_cmd.cmd);
            if(sendcommands(&user_cmd) != 0) errorhandler("Failed to execute the command, Make sure the request is valid");
            break;
        default:
            printf("Invalid command\n");
            break;
    }

    free(bashcmd);
    return 0;
}

void getcrate(struct hashnode_s* crate){
    (void)crate;
}

int execcrate(struct hashnode_s* crate, char *dcmd){
    int namespace_fds[6];
    int namespaces[6] = {CLONE_NEWUTS, CLONE_NEWNS, CLONE_NEWPID, CLONE_NEWIPC, CLONE_NEWCGROUP, CLONE_NEWNET};
    char *namespaces_file[6] = {"uts", "mnt", "pid", "ipc", "cgroup", "net"};
    char namespace_path[128];
    memset(namespace_path, 0, 128);

    for(int i = 0; i < 6; i++){
        sprintf(namespace_path, "/proc/%d/ns/%s", crate->pid, namespaces_file[i]);
        namespace_fds[i] = open(namespace_path, O_RDONLY);
        if(namespace_fds[i] > -1){
            setns(namespace_fds[i], namespaces[i]);
        }
    }
    pid_t child = fork();
    if( child == 0){
        char *token;
        char *delimit = "/";
        char execarg[16];
        if(access(dcmd, X_OK) == 0){
            token = (strtok(dcmd, delimit));
            while(token != NULL){
                strcpy(execarg, token);
                token = strtok(NULL, delimit);
            }
            execl(dcmd, execarg, NULL);
        }
    }
    waitpid(child, 0, 0);
    for(int x = 0; x < 6; x++){
        close(namespace_fds[x]);
    }
    exit(EXIT_SUCCESS);
}

enum COMMAND commandresolver(char *arg){
    enum COMMAND cmd;
    if(strcmp(arg, "image") == 0) cmd = IMAGE;
    else if(strcmp(arg, "run") == 0) cmd = RUN;
    else if(strcmp(arg, "ps") == 0) cmd = PS;
    else if(strcmp(arg, "start") == 0) cmd = START;
    else if(strcmp(arg, "stop") == 0) cmd = STOP;
    else if(strcmp(arg, "stopd") == 0) cmd = STOPD;
    else if(strcmp(arg, "exec") == 0) cmd = EXEC;
    else if(strcmp(arg, "create") == 0) cmd = CREATE;
    else if(strcmp(arg, "rm") == 0) cmd = RM;
    else if(strcmp(arg, "rmi") == 0) cmd = RMI;
    else return CMDERR;
    return cmd;
}

int sendcommands(struct commands_s *data){
    int fd, size = 0;
    struct sockaddr_un unix_sock;
    unsigned char buffer[sizeof(*data)];

    memset(&unix_sock, 0, sizeof(struct sockaddr_un));
    memset(buffer, 0, sizeof(struct commands_s));

    unix_sock.sun_family = AF_UNIX;
    strcpy(unix_sock.sun_path, "/var/lib/donkey/donkey.sock");

    fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if(fd < 0){
        errorhandler("Failed to create socket");
        goto finish;
    }
    if(connect(fd, (struct sockaddr*)&unix_sock, sizeof(unix_sock)) < 0){
        errorhandler("Failed to connect to socket, Check whether the daemon is running or not");
        goto finish;
    }

    if(data->cmd == STOPD || data->cmd == PS){
        size = bufferstream(data, buffer, STOPD);
    }
    else {
        size = data->cmd == CREATE ? bufferstream(data, buffer, CREATE) : bufferstream(data, buffer, 0); // Not suppose to "0" because enum command IMAGE is also "0". Fix me.
    }

    int rc = write(fd, buffer, size);
    if(rc == -1) {
        errorhandler("Failed to execute the command, Make sure the request is valid");
    }
finish:
    close(fd);
    return 0;
}

void errorhandler(const char *msg){
    perror(msg);
}
