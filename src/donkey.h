#ifndef DONKEY_H
#define DONKEY_H

#include <sys/utsname.h>
#include <fcntl.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>

#define STACK_SIZE (8*1024*1024)
#define MAX_PATH_SIZE 128
#define IMAGE_PATH "/var/lib/donkey/image/"
#define CRATE_PATH "/var/lib/donkey/crate/"
#define CGROUP_PATH "/sys/fs/cgroup/"
#define NSDIR "/var/lib/donkey/namespaces/"
#define TABLE_SIZE 128
#define NO_OF_REQ 516

enum COMMAND {
    ERR = -1, IMAGE, CREATE, START, STOP, RUN, EXEC, RM, RMI, PS, STOPD,
};

enum STATUS {
    STATUS_ERR = -1, RUNNING, EXITED
};

enum LOGLEVEL{
    LERROR=-1, LINFO, LDEBUG, LWARNING, LFATAL
};

struct hashnode_s{
    __pid_t pid;
    enum STATUS st;
    enum COMMAND cmd;
    time_t started_at;
    char hostname[16];
    char cratename[16];
    char imagename[16];
    char source[MAX_PATH_SIZE];
    char target[MAX_PATH_SIZE];
    struct utsname uts;
    char overlaycat[1024];
    struct hashnode_s *next;
};

struct hashtable {
    struct hashnode_s** head;
};

struct commands_s {     // Sends over socket with user input
    enum COMMAND cmd;
    struct cmd_s {
        char cratename[16];
        char imagename[16];
    } args;
};

int bufferstream(struct commands_s *msg, unsigned char *buffer, int iflag);

void listcrate();

unsigned int hash(char* str);

struct hashtable* createtable();

#endif // DONKEY_H
