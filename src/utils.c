#include "donkey.h"
#include <stdlib.h>

int bufferstream(struct commands_s *data, unsigned char *buffer, int iflag){
    int pos = 0;
    if(iflag == STOPD){
        *(int *)(buffer + pos) = data->cmd; pos += sizeof(int);
        return pos;
    }
    *(int *)(buffer + pos) = data->cmd; pos += sizeof(int);
    memcpy(buffer + pos, data->args.cratename, 16); pos += 16;
    if(iflag == CREATE){
        memcpy(buffer + pos, data->args.imagename, 16); pos += 16;
    }
    return pos;
}

unsigned int hash(char* str){
    int length = strlen(str);
    unsigned int value = 0;
    for(int i = 0; i < length; i++){
        value += str[i] * 37;
    }
    return value % TABLE_SIZE;
}

struct hashtable* createtable(void){
    struct hashtable* ht = (struct hashtable*)calloc(1, sizeof(struct hashtable));
    ht->node = calloc(TABLE_SIZE, sizeof(struct hashnode_s*) * TABLE_SIZE);
    if(ht == NULL){
        exit(EXIT_FAILURE);
    }
    for(int i=0; i < TABLE_SIZE; i++) ht->node[i] = NULL;
    return ht;
}

int insertnode(struct hashtable *table, struct hashnode_s* head){
    unsigned int name = hash(head->cratename);
    struct hashnode_s *newnode = malloc(sizeof(struct hashnode_s));
    if(newnode == NULL) return -1;
    newnode = head;
    // newnode->pid = head->pid;
    // newnode->st = head->st;
    // newnode->uts = head->uts;
    // strcpy(newnode->cratename, head->cratename);
    // strcpy(newnode->imagename, head->imagename);
    // strcpy(newnode->hostname, head->hostname);
    // strcpy(newnode->overlaycat, head->overlaycat);
    // strcpy(newnode->source, head->source);
    // strcpy(newnode->target, head->target);
    newnode->next = table->node[name];
    table->node[name] = newnode;
    return 0;
}

int removenode(struct hashtable *table, struct commands_s* cmd){
    unsigned int name = hash(cmd->args.cratename);
    if(strlen(cmd->args.cratename) < 1) return -1;
    struct hashnode_s *at = table->node[name];
    printf("Table No : %d and pointer : %p\n", name, table->node[name]);
    while(at != NULL){
        if(strcmp(at->cratename, cmd->args.cratename) == 0){
            if(at->next != NULL) at = at->next;
            free(at);
            break;
        }
        at = at->next;
    }
    return 0;
}

void getnode(struct hashtable *table, struct commands_s* cmd, struct hashnode_s* node){
    (void)node;
    unsigned int name = hash(cmd->args.cratename);
    if(strlen(cmd->args.cratename) < 1)return;
    struct hashnode_s *at = table->node[name];
    printf("Table No : %d and pointer : %p\n", name, table->node[name]);
    while(at != NULL){
        if(strcmp(at->cratename, cmd->args.cratename) == 0){
            node = at;
            break;
        }
        at = at->next;
    }
}
