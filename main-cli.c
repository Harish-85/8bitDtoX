
#include <dirent.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <asm-generic/errno-base.h>
#include <libevdev-1.0/libevdev/libevdev.h>
#include <libevdev-1.0/libevdev/libevdev-uinput.h>
#include <sys/stat.h>

int GetFilesCountInDir(char* path) {


    DIR* dir =opendir(path);

    if (dir == NULL) {
        perror("Dir is null");
        return 0;
    }

    int count = 0;

    struct dirent* dirEntry;
    while ((dirEntry = readdir(dir)) != NULL) {
        char* evFileName = dirEntry->d_name;

        if (strcmp(evFileName, ".") == 0 || strcmp(evFileName,"..") ==0) {
            //idk what these files are but i assume it is hidden files
            continue;
        }

        char fullPath[300];
        snprintf(fullPath,sizeof(fullPath),"%s/%s",path,evFileName);

        struct stat fileStat;
        if ((stat(fullPath,&fileStat)) == -1) {
            continue;
        }

        if (!S_ISDIR(fileStat.st_mode)) {
            count++;
        }
    }

    return count;
}


struct libevdev**  FindKeyboards( int* out_count) {
    char* path = "/dev/input/";

    DIR* dir =opendir(path);

    if (dir == NULL) {
        perror("Dir is null");
        return NULL;
    }

    int fileCount = GetFilesCountInDir(path);
    //printf("%d\n", fileCount);

    struct libevdev **keyboards = malloc(fileCount * sizeof(struct libevdev*));
    int index = 0;

    struct dirent* dirEntry;
    while ((dirEntry = readdir(dir)) != NULL) {
        char* evFileName = dirEntry->d_name;

        if (strcmp(evFileName, ".") == 0 || strcmp(evFileName,"..") ==0) {
            //idk what these files are but i assume it is hidden files
            continue;
        }

        char filePath[100];
        strcpy(filePath,path);

        strcat(filePath,evFileName);

        //printf("checking %s\n" , filePath);
        int fd = open(filePath,O_RDONLY | O_NONBLOCK);

        if (fd == -1) continue;

        struct libevdev *dev;
        int res = libevdev_new_from_fd(fd,&dev);

        if (res <= -1) continue;


        //check if it is a keyboard or mouse
        int hasEvent = libevdev_has_event_type(dev,EV_KEY);
        int hasKeyboardKey = libevdev_has_event_code(dev,EV_KEY,KEY_SEMICOLON)&&
            libevdev_has_event_code(dev,EV_KEY,KEY_P) &&
                libevdev_has_event_code(dev,EV_KEY,KEY_0) &&
                    libevdev_has_event_code(dev,EV_KEY,KEY_ENTER)
            ;
        int hasMouseKeys = libevdev_has_event_code(dev,EV_KEY,BTN_LEFT) &&
            libevdev_has_event_code(dev,EV_KEY,BTN_RIGHT) &&
                libevdev_has_event_code(dev,EV_KEY,BTN_MIDDLE);


        if (hasEvent && (hasKeyboardKey || hasMouseKeys)) {
            //probably a keyboard
            keyboards[index] = dev;
            index++;

        }else {
            libevdev_free(dev);
            close(fd);
        }
    }

    //printf("Found %d keyboards" , index+1);

    int count = index;
    keyboards = realloc(keyboards,count * sizeof(struct libevdev*));

    *out_count = count;
    return keyboards;

}


int GetKeyPress(int devicesCount, struct libevdev **devices) {
    int macroCode = -1;

    //record keys
    while (1) {
        for (int i =0;i<devicesCount;++i) {
            struct libevdev* device = devices[i];

            if (!libevdev_has_event_pending(device) ){
                continue;
            }

            struct input_event ev;
            while (libevdev_next_event(device,LIBEVDEV_READ_FLAG_NORMAL,&ev) != -EAGAIN) {
                if (ev.type != EV_KEY) continue;

                macroCode = ev.code;
                break;
            }
        }
        if (macroCode != -1) break;
    }
    return macroCode;
}

void PrintHelp() {
    char* helpMsg = "Use rec-l4 and rec-r4 to record the macro for the l4 and r4 button actions respectively \n"
                    "use start to start the background daemon \n"
                    "use stop to stop the background daemon\n";
    printf("%s",helpMsg);
}

struct MacroConfig {
    int l4;
    int r4;

};

struct MacroConfig ReadConfig(){


    struct MacroConfig config;
    config.l4 = -1;
    config.r4 = -1;

    char path[1024] ;
    getcwd( path,sizeof(path));
    strcat(path,"/config.txt");

    FILE* file = fopen(path,"r");

    if (file == NULL) return config;

    char l4[50];


    if (fgets(l4,50,file) != NULL) {
        l4[strcspn(l4, "\r\n")] = '\0';
        config.l4 = libevdev_event_code_from_name(EV_KEY,l4);
    }

    char r4[50];


    if (fgets(r4,50,file) != NULL) {
        r4[strcspn(r4, "\r\n")] = '\0';
        config.r4 = libevdev_event_code_from_name(EV_KEY,r4);
    }

    fclose(file);
    return config;
}

void WriteConfig(struct MacroConfig cfg) {

    char path[1024] ;
    getcwd( path,sizeof(path));
    strcat(path,"/config.txt");


    const char* l4 =libevdev_event_code_get_name(EV_KEY,cfg.l4);
    const char* r4 =libevdev_event_code_get_name(EV_KEY,cfg.r4);

    char fileData[100];
    snprintf(fileData,sizeof(fileData),"%s\n%s",l4,r4);

    FILE* file = fopen(path,"w");

    fputs(fileData,file);

    fclose(file);

}

void StartApp(struct MacroConfig cfg) {

    char path[1024] ;
    getcwd( path,sizeof(path));
    char daemonCmd[1024];
    snprintf(daemonCmd,sizeof(daemonCmd),"%s%s %d %d",path,"/8bitdoDtoX-daemon",cfg.l4,cfg.r4);

    printf("%s\n",daemonCmd);

    system(daemonCmd);

}


int main(int argc, char *argv[]) {


    struct MacroConfig cfg= ReadConfig();

    printf("%d\n%d\n",cfg.l4,cfg.r4);
    //printf("%d\n%d\n",cfg.l4,cfg.r4);


    int devicesCount = 0;

    if (argc < 2) {
        StartApp(cfg);
        perror("Failed: atleast 1 argument needed\n");
        PrintHelp();
        return EXIT_FAILURE;
    }

    printf("%s\n",argv[1]);

    if (strcmp(argv[1],"start")==0) {
        printf("%s\n","Successfully started process");
    }
    if (strcmp(argv[1],"rec-l4")==0) {

        printf("Recording l4 .. press the key you want to store : \n");
        sleep(1);
        struct libevdev** devices = FindKeyboards( &devicesCount);
        int macroCode = GetKeyPress(devicesCount, devices);
        printf("%d\n",macroCode);
        cfg.l4 = macroCode;
        WriteConfig(cfg);
    }
    if (strcmp(argv[1],"rec-r4")==0) {

        struct libevdev** devices = FindKeyboards( &devicesCount);
        int macroCode = GetKeyPress(devicesCount, devices);
    }

    //printf("%s", libevdev_event_code_get_name(EV_KEY,macroCode));
}
