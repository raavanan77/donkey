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
#include <string.h>

#define STACK_SIZE (8*1024*1024)
#define MAX_PATH_SIZE 128
#define MESSAGE_LEN 256
#define IMAGE_PATH "/var/lib/donkey/image/"
#define CRATE_PATH "/var/lib/donkey/crate/"
#define CGROUP_PATH "/sys/fs/cgroup/"
#define NSDIR "/var/lib/donkey/namespaces/"
#define TABLE_SIZE 128
#define NO_OF_REQ 516

enum COMMAND { CMDERR = -1, IMAGE, CREATE, START, STOP, RUN, EXEC, RM, RMI, PS, STOPD };

enum STATUS { STATUS_ERR = -1, IDLE, RUNNING, EXITED };

enum LOGLEVEL{ LERROR =- 1, LINFO, LDEBUG, LWARNING, LFATAL };

enum SMSG { MERR = -1, MSG, CDATA };

struct hashnode_s{
    __pid_t pid;
    enum STATUS st;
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
    struct hashnode_s** node;
};

struct commands_s {     // Sends over socket with user input
    enum COMMAND cmd;
    struct cmd_s {
        char cratename[16];
        char imagename[16];
    } args;
};

struct donkey_h {
    enum SMSG msgtype;
    int payloadlen;
    union payload {
        char message[MESSAGE_LEN];
        struct hashnode_s crate;
    } pload;
};

unsigned int hash(char* str);

struct hashtable* createtable(void);

int insertnode(struct hashtable *table, struct hashnode_s* head);

int bufferstream(struct commands_s *msg, unsigned char *buffer, int iflag);

void getnode(struct hashtable *table, struct commands_s* cmd, struct hashnode_s* node);

#endif // DONKEY_H
