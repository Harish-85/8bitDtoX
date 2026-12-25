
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

        printf("reached\n");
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
    printf("%d\n", fileCount);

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

        printf("checking %s\n" , filePath);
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

    printf("Found %d keyboards" , index+1);

    int count = index;
    keyboards = realloc(keyboards,count * sizeof(struct libevdev*));

    *out_count = count;
    return keyboards;

}

int main(int argc, char *argv[]) {
    int devicesCount = 0;
    struct libevdev** devices = FindKeyboards( &devicesCount);


    for (int i =0;i<devicesCount;++i) {
        const char* name = libevdev_get_name( devices[i]);
        printf("%s\n",name);
    }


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

    printf("%s", libevdev_event_code_get_name(EV_KEY,macroCode));
}