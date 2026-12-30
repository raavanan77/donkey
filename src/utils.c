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

void listcrate(){
    DIR *dir;
    struct dirent *entry;
    dir = opendir(CRATE_PATH);
    if(dir == NULL){
        printf("Error listing crates\n");
    }
    while((entry = readdir(dir)) != NULL){
        if(entry->d_type == DT_DIR && strlen(entry->d_name) > 2) printf("%s\n",entry->d_name);
    }
    if(closedir(dir) == -1) printf("ERROR closing Dir");
}

unsigned int hash(char* str){
    int length = strlen(str);
    unsigned int value = 0;
    for(int i = 0; i < length; i++){
        value += str[i] * 37;
    }
    return value % TABLE_SIZE;
}

struct hashtable* createtable(){
    struct hashtable* ht = (struct hashtable*)calloc(1, sizeof(struct hashtable));
    ht->head = calloc(TABLE_SIZE, sizeof(struct hashtable));
    if(ht == NULL){
        exit(EXIT_FAILURE);
    }
    for(int i=0; i < TABLE_SIZE; i++) ht->head[i] = NULL;
    return ht;
}

int insertnode(struct hashnode_s* head){
    unsigned int name = hash(head->cratename);
    if(name < 0) return -1;
    struct hashnode_s *newnode = malloc(sizeof(struct hashnode_s));
    if(newnode == NULL) return -1;

    return 0;
}

void removenode(struct hashtable* head){

}
