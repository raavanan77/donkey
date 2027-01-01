/*-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/
    Made with hope and hunger by Raavanan  /
    Drink water, stay hydrated             /
-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/*/

#define _GNU_SOURCE
#include "donkey.h"
#include <asm-generic/errno.h>
#include <asm-generic/errno-base.h>
#include <dirent.h>
#include <err.h>
#include <errno.h>
#include <ftw.h>
#include <poll.h>
#include <sched.h>
#include <signal.h>
#include <stdint.h>
#include <sys/mount.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/syscall.h>
#include <sys/syslog.h>
#include <sys/un.h>
#include <sys/wait.h>
#include <syslog.h>
#include <unistd.h>

static volatile int keep_running = 1;
struct hashtable *ht = NULL;

void listcrate();
void stopdaemon(int sig);
void errorhandler(char *usercmd);
void startcrate(struct commands_s *cmd, struct hashnode_s *crate_data);

static void donkeyshoe();
static int spawn(struct hashnode_s* crate);
static int remove_entry(const char *path, const struct stat *sb, int type, struct FTW *ftwbuf);

int stopcrate(struct commands_s *cmd);
int createcrate(struct commands_s *path);
int removecrate(struct commands_s *cmd, char *output);
int commandresolver(struct commands_s *cmd, struct hashnode_s *crate_data);
int acknowledgeuser(struct pollfd *fd, struct hashnode_s *crate_data);

int main(int argc, char* argv[]){
    struct sigaction sa;
    memset(&sa, 0, sizeof(struct sigaction));
    sa.sa_handler = stopdaemon;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;

    // Init the deamon
    openlog("donkeyd", LOG_PID, LOG_DAEMON);
    if(argc > 1) if(strcmp(argv[1], "daemon") == 0) donkeyshoe();
    syslog(LOG_INFO, "ARG : %s", argv[1]);
    syslog(LOG_NOTICE, "Daemon started, PID: %d", getpid());

    ht = createtable();               // Hashtable to store the state of the crates
    int no_of_connections = 1;          // Socket's connection
    struct pollfd fds[10];              // = (struct pollfd*)calloc(no_of_connections, sizeof(struct pollfd));
    struct sockaddr_un unix_sock;
    struct commands_s usercmd;
    struct hashnode_s carry;

    memset(&unix_sock, 0, sizeof(struct sockaddr_un));
    memset(&usercmd, 0, sizeof(struct commands_s));
    memset(&carry, 0, sizeof(struct hashnode_s));
    memset(fds, 0, sizeof(struct pollfd) * 10);

    // Create, Bind and Listen an Unix socket
    fds[0].fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if(fds[0].fd == -1) errorhandler("Failed to create a socket");

    unix_sock.sun_family = AF_UNIX;
    strcpy(unix_sock.sun_path, "/var/lib/donkey/donkey.sock");

    unlink("/var/lib/donkey/donkey.sock");

    if(bind(fds[0].fd, (struct sockaddr*)&unix_sock, sizeof(unix_sock)) < 0) errorhandler("socket failed to bind");

    if(listen(fds[0].fd, NO_OF_REQ) < 0) errorhandler("Socket failed to listen");
    fds[0].events = POLLIN;

    if(sigaction(SIGINT,&sa, NULL) == -1){
        errorhandler("SIGINT Failed");
        exit(EXIT_FAILURE);
    }

    while(keep_running){
        int polled_fd = poll(fds, no_of_connections, -1);
        if(polled_fd < 1) continue;

        for(int i = 0; i < no_of_connections; i++){
            // Poll the connections for incoming event
            if(fds[i].revents & POLLIN){
                if(i != 0){
                    memset(&usercmd, 0, sizeof(usercmd));

                    int recvbytes = read(fds[i].fd, &usercmd.cmd, sizeof(enum COMMAND));
                    syslog(LOG_NOTICE, "CMD :%d", usercmd.cmd);

                    if(recvbytes < 1){ // Close client connection since no bytes read
                        if(close(fds[i].fd) == 0) syslog(LOG_NOTICE, "Client closed");
                        for(int j = i; j < no_of_connections - 1; j++){
                            fds[j] = fds[j+1];
                        }
                        no_of_connections--;

                        /*
                         * // Realloc to temp fd struct pointer then hand over it back to fds
                         * struct pollfd *tfd = realloc(fds, no_of_connections * sizeof *fds);
                         * if(tfd != NULL) fds = tfd;
                        */

                        i--;
                        continue; // Done, skipping with continue to avoid listen for new client
                    }

                    syslog(LOG_NOTICE, "Message :%d", usercmd.cmd);
                    if(usercmd.cmd == CREATE){
                        recvbytes = read(fds[i].fd, &usercmd.args.cratename, 16);
                        usercmd.args.cratename[recvbytes] = '\0';

                        recvbytes = read(fds[i].fd, &usercmd.args.imagename, 16);
                        usercmd.args.imagename[recvbytes] = '\0';
                    }
                    else if(usercmd.cmd == STOPD){
                        syslog(LOG_NOTICE, "Shutting down daemon");
                    }
                    else{
                        recvbytes = read(fds[i].fd, usercmd.args.cratename, 16);
                        usercmd.args.cratename[recvbytes] = '\0';
                    }

                    syslog(LOG_NOTICE, "Cname :%s Iname :%s", usercmd.args.cratename, usercmd.args.imagename);
                    if(commandresolver(&usercmd, &carry) != 0){
                        if(usercmd.cmd == CREATE) syslog(LOG_NOTICE, "Commands failed");
                        //exit(EXIT_FAILURE);
                    }
                    continue;
                }

                // Accept new connection and realloc the FDs array
                polled_fd = accept(fds[i].fd, NULL, NULL);
                if(polled_fd > 0){
                    //fds = realloc(fds, no_of_connections + 1);
                    fds[no_of_connections].fd = polled_fd;
                    fds[no_of_connections].events = POLLIN;
                    no_of_connections++;
                    syslog(LOG_NOTICE, "Connected to client");
                }
            }
        }
    }

    // Close all connections safely before free the memory of FDs
    for(int c=0; c < no_of_connections; c++){
        close(fds[c].fd);
    }

    //free(fds);
    closelog();
    free(ht->node);
    free(ht);
    exit(EXIT_SUCCESS);
}

static void donkeyshoe(){
    __pid_t daemon = fork();

    if(daemon < 0) exit(EXIT_FAILURE);
    if(daemon > 0) exit(EXIT_SUCCESS);

    if(setsid() < 0) exit(EXIT_FAILURE);

    signal(SIGCHLD, SIG_IGN);
    signal(SIGHUP, SIG_IGN);

    daemon = fork();
    if(daemon == 0) syslog(LOG_NOTICE,"Daemon Process :%d\n", getpid());
    if(daemon < 0) exit(EXIT_FAILURE);
    if(daemon > 0) exit(EXIT_SUCCESS);

    umask(0);

    chdir("/");

    int x;
    for(x=sysconf(_SC_OPEN_MAX); x>=0;x--){
        close(x);
    }

}

int commandresolver(struct commands_s *cmd, struct hashnode_s *crate_data){
    syslog(LOG_NOTICE, "Solving a command :%d", cmd->cmd);
    switch (cmd->cmd){
        case CREATE:
            if(createcrate(cmd) == 0) return 0;
            return 1;
        case PS:
            listcrate();
            break;
        case RUN:
            startcrate(cmd, crate_data);
            break;
        case RM:
            char out[MAXNAMLEN];
            removecrate(cmd, out);
            break;
        case RMI:
            break;
        case START:
            startcrate(cmd, crate_data);
            break;
        case STOP:
            stopcrate(cmd);
            break;
        case STOPD:
            syslog(LOG_NOTICE, "Stopping daemon");
            stopdaemon(1);
            return 0;
        default:
            break;
    }
    return 1;
}

void startcrate(struct commands_s *cmd, struct hashnode_s *crate_data){
    struct stat crate_dir;
    memset(&crate_dir, 0, sizeof(struct stat));
    char *crate_prop_path = malloc(MAX_PATH_SIZE);
    memset(crate_prop_path, 0, MAX_PATH_SIZE);

    sprintf(crate_data->target, "%s%s", CRATE_PATH, cmd->args.cratename);
    stat(crate_data->target, &crate_dir);

    if(S_ISDIR(crate_dir.st_mode)){
        struct hashnode_s* rdata = (struct hashnode_s*)crate_data;

        snprintf(crate_prop_path, MAXNAMLEN, "%s%s", crate_data->target, "/props.txt");
        syslog(LOG_NOTICE, "Crate path @ %s, Properties file @ %s\n", crate_data->target, crate_prop_path);

        FILE* crate_prop_file = fopen(crate_prop_path, "r");
        int iscrate_proc = fread(rdata, sizeof(struct hashnode_s), 1, crate_prop_file);
        syslog(LOG_INFO, "Crate name : %s", rdata->cratename);
        syslog(LOG_INFO, "Crate hostname : %s", rdata->hostname);
        syslog(LOG_INFO, "Crate image name : %s", rdata->imagename);
        syslog(LOG_INFO, "Crate Overlay : %s", rdata->overlaycat);
        syslog(LOG_INFO, "Crate's source : %s", rdata->source);
        syslog(LOG_INFO, "Crate's target : %s", rdata->target);

        if(iscrate_proc > 0){
            syslog(LOG_NOTICE, "crate_prop_path :%s\n overlay :%s", rdata->target, rdata->overlaycat);
            crate_data->pid = fork();

            if(crate_data->pid == 0){
                syslog(LOG_NOTICE, "Crate spawning called");
                // Spawn a crate
                if(spawn(crate_data) != 0) errorhandler("Spawning crate failed");
                syslog(LOG_NOTICE, "Crate Spawned");
                if(strlen(rdata->source) > 0){
                    strcpy(crate_data->source, rdata->source);
                }
                exit(EXIT_SUCCESS);
            }

            signal(SIGCHLD, SIG_IGN);
            //return 0;
        }
        fclose(crate_prop_file);
    }
    free(crate_prop_path);
}

int stopcrate(struct commands_s *cmd){
    char *nsd = malloc(256);

    getnode()

    syslog(LOG_NOTICE, "Stopping Crate :%s", crate_data->cratename);
    syslog(LOG_NOTICE, "Crate PID : %d", crate_data->pid);

    if(kill(crate_data->pid, SIGTERM) == 0) {  // This is not suppose to happen fix this
        sprintf(nsd, "%sns/%s/pid", NSDIR, crate_data->cratename);
        if(umount(nsd) < 0) syslog(LOG_ERR, "umount %s failed", nsd);
        syslog(LOG_NOTICE, "Crate %s is shutdown", crate_data->cratename);
    }

    free(nsd);
    return 0;
}

int createcrate(struct commands_s *path){
    char *udir = malloc(MAX_PATH_SIZE);
    char *crate_prop_path = malloc(MAX_PATH_SIZE);
    struct hashnode_s *crate_data = calloc(1, sizeof(struct hashnode_s));
    const char* upperdirs[3] = {"/diff", "/work", "/merged"};

    syslog(LOG_NOTICE, "Creating paths for %s crate", crate_data->cratename);
    if(strlen(path->args.cratename) < 4) syslog(LOG_ERR, "Crate name should be more than 3 letters");
    sprintf(crate_data->target, "%s%s", CRATE_PATH, path->args.cratename);

    syslog(LOG_NOTICE, "Creating path %s", crate_data->target);
    sprintf(crate_prop_path, "%s%s/props.txt", CRATE_PATH, path->args.cratename);

    syslog(LOG_NOTICE, "Creating path %s", crate_prop_path);
    if(mkdir(crate_data->target, 0755) != 0) syslog(LOG_ERR, "Creating crate failed");

    for(int i = 0; i < 3; i++){
        sprintf(udir, "%s%s", crate_data->target, upperdirs[i]);
        syslog(LOG_NOTICE, "Creating path %s", udir);
        if(mkdir(udir, 0755) != 0) syslog(LOG_ERR, "Creating %s dir failed", udir);
    }

    if(strlen(path->args.imagename) > 0){
        sprintf(crate_data->source, "%s%s", IMAGE_PATH, path->args.imagename);
        sprintf(crate_data->hostname, "%s", path->args.cratename);
        sprintf(crate_data->overlaycat, "lowerdir=%s,upperdir=%s/diff,workdir=%s/work", crate_data->source, crate_data->target, crate_data->target);

        //syslog(LOG_NOTICE, "Creating path %s", crate_data->source);
        syslog(LOG_NOTICE, "Folder name %s", crate_data->hostname);
        syslog(LOG_NOTICE, "source img path : %s crate path : %s", crate_data->source, crate_data->target);
        syslog(LOG_NOTICE, "overlay param :%s", crate_data->overlaycat);
    }

    strcpy(crate_data->target, udir);
    FILE* crate_prop_file = fopen(crate_prop_path, "w+");
    syslog(LOG_INFO, "Crate name : %s", path->args.cratename);
    syslog(LOG_INFO, "Crate hostname : %s", crate_data->hostname);
    syslog(LOG_INFO, "Crate image name : %s", path->args.imagename);
    syslog(LOG_INFO, "Crate Overlay : %s", crate_data->overlaycat);
    syslog(LOG_INFO, "Crate's source : %s", crate_data->source);
    syslog(LOG_INFO, "Crate's target : %s", crate_data->target);

    if(fwrite(crate_data, sizeof(struct  hashnode_s), 1, crate_prop_file) > 0){
        syslog(LOG_NOTICE, "Crate created successfully");
        free(udir);
        free(crate_data);
        free(crate_prop_path);
        fclose(crate_prop_file);
        return 0;
    }
    else{
        syslog(LOG_NOTICE, "Crate created failed");
    }

    free(udir);
    free(crate_data);
    free(crate_prop_path);
    fclose(crate_prop_file);
    return -1;
}

int removecrate(struct commands_s *cmd, char *output){
    //if(crate_data->st == RUNNING) return -1;
    int result = -1, err = 0;
    struct stat dir;
    memset(&dir, 0, sizeof(struct stat));
    char *path = malloc(MAX_PATH_SIZE);
    memset(path, 0, MAX_PATH_SIZE);

    sprintf(path, "%s%s", CRATE_PATH, cmd->args.cratename);
    result = stat(path, &dir); err = errno;
    syslog(LOG_INFO, "Crate %s path is at %s", cmd->args.cratename, path);

    if(result == -1) syslog(LOG_ERR, "stat %s failed due to : %s with error %d", path, strerror(err), err);

    if(S_ISDIR(dir.st_mode)){
        result = nftw(path, remove_entry, 16, FTW_DEPTH | FTW_MOUNT | FTW_PHYS);
        err = errno;
        if(result == -1) syslog(LOG_ERR, "Removing crate %s failed due to : %s with error %d", path, strerror(err), err);
    }
    else{
        strcpy(output, "Crate not found");
    }

    free(path);
    return 0;
}

static int remove_entry(const char *path, const struct stat *sb, int type, struct FTW *ftwbuf){
    (void)sb; (void)type; (void)ftwbuf;
    return remove(path);
}

static int spawn(struct hashnode_s* crate){
    struct stat dir;
    int oldrootexists = 0;
    char *nsdir = malloc(MAX_PATH_SIZE);
    char *pid_fd = malloc(MAX_PATH_SIZE);
    char *crate_prop_path = malloc(MAX_PATH_SIZE);
    char *cgroupcrate = malloc(MAX_PATH_SIZE);

    memset(&dir, 0, sizeof(struct stat));

    if(unshare(CLONE_NEWUTS | CLONE_NEWNS | CLONE_NEWPID | CLONE_NEWIPC | CLONE_NEWCGROUP | CLONE_NEWNET) == 0){
        syslog(LOG_NOTICE, "Unshare success");
        sprintf(nsdir, "%sns/%s", NSDIR, crate->hostname);

        if(mkdir(nsdir, 0755) == -1) syslog(LOG_ERR, "ns mkdir failed");
        sprintf(pid_fd, "%s/pid", nsdir);
        int fd = open(pid_fd, O_CREAT | O_RDONLY, 0644);
        if(fd < 0){
            syslog(LOG_ERR, "creating PID Namespace file failed: %s", strerror(errno));
        }
        close(fd);

        sprintf(crate_prop_path, "/proc/%d/ns/pid", getpid());
        if(mount(crate_prop_path, pid_fd, NULL, MS_BIND, NULL) == -1) syslog(LOG_ERR, "mounted failed");
        syslog(LOG_NOTICE, "mounted %s", crate_prop_path);
    }

    // Setting hostname from arg
    if(sethostname(crate->hostname, strlen(crate->hostname)) == -1){
        syslog(LOG_ERR, "sethostname");
    }

    // get hostname
    if(uname(&crate->uts) == -1){
        syslog(LOG_ERR, "uname");
    }

    // Mount Private the root '/'
    if(mount(NULL, "/", NULL, MS_REC | MS_PRIVATE, NULL) == -1) syslog(LOG_ERR, "MS_PRIVATE failed");

    // Mount overlay
    if(mount("overlay", crate->target, "overlay", 0, crate->overlaycat) == -1) syslog(LOG_ERR, "Mount overlay on target %s with arg %s failed", crate->target, crate->overlaycat);
    // Mount --bind
    if(mount(crate->target, crate->target, NULL, MS_BIND , NULL) == -1) syslog(LOG_ERR, "Mount bind failed");

    // change dir to newroot
    if(chdir(crate->target) == -1) syslog(LOG_ERR, "Can't chdir");

    stat("oldroot", &dir);
    if(S_ISDIR(dir.st_mode)) oldrootexists = 1;
    syslog(LOG_NOTICE, "OLD :%d\n", oldrootexists);

    // make dir for oldroot
    if(oldrootexists == 0){
        if(mkdir("oldroot", 0755) == -1){
            syslog(LOG_ERR, "mkdir oldroot failed");
            exit(EXIT_FAILURE);
        }
    }

    // pivot_root Change new file system as root '/'
    if(syscall(SYS_pivot_root, ".", "oldroot") != 0) syslog(LOG_ERR, "Pivot syscall failed");

    // umount old root file system
    if(umount2("oldroot", MNT_DETACH) == -1) syslog(LOG_ERR, "Unmount of oldroot failed");

    // mount proc and dev
    if(mount("sysfs", "/sys", "sysfs", 0, NULL) == -1) syslog(LOG_ERR, "Mount sys");
    if(mount("devtmpfs", "/dev", "devtmpfs", 0, NULL) == -1) syslog(LOG_ERR, "Mount dev");

    pid_t child_f = fork();
    if(child_f == 0){
        if(mount("proc", "/proc", "proc", 0, NULL) == -1) syslog(LOG_ERR, "Mount proc");
        syslog(LOG_NOTICE, "UTS.nodename inside crate : %s", crate->uts.nodename);

        child_f = getpid();
        syslog(LOG_NOTICE, "PID inside crate :%d", child_f);

        signal(SIGTERM, SIG_DFL);  // Allow termination
        signal(SIGINT, SIG_DFL);

        while(1) pause();
        umount(pid_fd);

        exit(0);
    }
    crate->pid = child_f;
    crate->st = RUNNING;
    insertnode(ht, crate);

    free(nsdir);
    free(pid_fd);
    free(crate_prop_path);
    free(cgroupcrate);
    return 0;
}

void listcrate(){
    DIR *dir;
    struct dirent *entry;
    dir = opendir(CRATE_PATH);
    if(dir == NULL){
        printf("Error listing crates\n");
    }
    printf("crate\n-----\n");
    while((entry = readdir(dir)) != NULL){
        if(entry->d_type == DT_DIR && strlen(entry->d_name) > 2) printf("%s\n",entry->d_name);
    }
    if(closedir(dir) == -1) printf("ERROR closing Dir");
}

void errorhandler(char *usercmd){
    perror("ERROR Message:");
    syslog(LOG_ERR, "%s", usercmd);
    exit(EXIT_FAILURE);
}

void stopdaemon(int sig){
    (void)sig;
    keep_running = 0;
}

int acknowledgeuser(struct pollfd *fd, struct hashnode_s *crate_data){
    (void)fd;
    (void)crate_data;
    return 0;
}
