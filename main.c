#include <stdio.h>
#include <unistd.h>
#include <linux/input.h>
#include <linux/uinput.h>
#include <libevdev-1.0/libevdev/libevdev.h>
#include <libevdev-1.0/libevdev/libevdev-uinput.h>

#include <fcntl.h>
#include <stdlib.h>
#include <unistd.h>
#include <dirent.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <poll.h>

const int XINPUT_8BITDO_VENDOR_ID = 0x2dc8;
const int XINPUT_8BITDO_PRODUCT_ID = 0x310a;

const int DINPUT_8BITDO_VENDOR_ID = 0x2dc8;
const int DINPUT_8BITDO_PRODUCT_ID = 0x301d;

const int XBOX_VENDOR_ID = 0x045e;
const int XBOX_PRODUCT_ID = 0x02ea;

struct libevdev * GetDeviceByID(int vendorId, int productId) {
    const char* path = "/dev/input/";

    DIR* dir =opendir(path);

    if (dir == NULL) {
        perror("Dir is null");
        return NULL;
    }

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
        int fd = open(filePath,O_RDONLY);

        if (fd == -1) continue;

        struct libevdev *dev;
        int res = libevdev_new_from_fd(fd,&dev);

        if (res <= -1) continue;
//        close(fd);

        int devProductID = libevdev_get_id_product(dev);
        int devVenderId =libevdev_get_id_vendor(dev);


        if (libevdev_get_id_product(dev) == productId &&
            libevdev_get_id_vendor(dev) == vendorId) {
            //8bitdo2c wired controller

            if (libevdev_has_event_code(dev,EV_REL,REL_X) || libevdev_has_event_code(dev,EV_KEY,KEY_APOSTROPHE)) {
                // this is a mouse & keybaord type input for whatever reason
                libevdev_free(dev);
                continue;
            }

            printf("Found controller in %s \n" , filePath);

            return dev;
        }else {
            libevdev_free(dev);
            printf("%x %x\n", devProductID,devVenderId);
        }

    }
    return NULL;
}

void TranslateSticks(struct libevdev_uinput *xbox, int type, int code, u_int8_t val) {
    //val should be translated from 0 - 255 to -32768 - 32767
    float normalizedVal = (float) (val - 128) / 128.0f;
    int adjustedVal = (int) ((normalizedVal) * 32767);


    int rc = libevdev_uinput_write_event(xbox, type, code, adjustedVal);

    if (rc != 0) {
        perror("Failed to write input event\n");
    }
    libevdev_uinput_write_event(xbox,EV_SYN, SYN_REPORT, 0);
}

void TranslateDpad(struct libevdev_uinput *xbox, int type, int code, u_int8_t val) {
    //val should be translated from 0 - 255 to -32768 - 32767
    float normalizedVal = (float) (val - 128) / 128.0f;
    int adjustedVal = (int) ((normalizedVal) * 32767);


    int rc = libevdev_uinput_write_event(xbox, type, code, adjustedVal);

    if (rc != 0) {
        perror("Failed to write input event\n");
    }
    libevdev_uinput_write_event(xbox,EV_SYN, SYN_REPORT, 0);
}

void TranslateTriggers(struct libevdev_uinput *xbox, int type, int code, u_int8_t val) {
    //val should be translated from 0 - 255 to -32768 - 32767
    float normalizedVal = (float) (val - 128) / 128.0f;
    int adjustedVal = (int) ((normalizedVal) * 32767);


    int rc = libevdev_uinput_write_event(xbox, type, code, adjustedVal);

    if (rc != 0) {
        perror("Failed to write input event\n");
    }
    libevdev_uinput_write_event(xbox,EV_SYN, SYN_REPORT, 0);
}

void DirectTranslate(struct libevdev_uinput *xbox, int type, int code, int value) {
    int rc = libevdev_uinput_write_event(xbox, type, code, value);
    if (rc != 0) {
        perror("Failed to write input event\n");
    }
    libevdev_uinput_write_event(xbox,EV_SYN, SYN_REPORT, 0);
}

void SendMacroEvent( struct libevdev_uinput *macro,int code,int val) {
    int rc = libevdev_uinput_write_event(macro, EV_KEY, code, val);
    if (rc != 0) {
        perror("Failed to write input event\n");
    }
    libevdev_uinput_write_event(macro,EV_SYN, SYN_REPORT, 0);
}

struct input_event ev;
void TranslateDToX(struct libevdev *controller, struct libevdev_uinput *xboxUInput, struct libevdev_uinput *macroUinput,int l4Key,int r4Key) {
    libevdev_next_event(controller,LIBEVDEV_READ_FLAG_NORMAL,&ev);

    //translate analog events
    if (ev.type == EV_ABS  ) {
        //left stick
        if (ev.code == ABS_X || ev.code == ABS_Y) {
            TranslateSticks(xboxUInput,ev.type,ev.code,ev.value);
        }

        // Right stick
        if (ev.code == ABS_Z ) {
            TranslateSticks(xboxUInput,ev.type,ABS_RX,ev.value);
        }
        if (ev.code == ABS_RZ ) {
            TranslateSticks(xboxUInput,ev.type,ABS_RY,ev.value);
        }

        if (ev.code == ABS_HAT0X || ev.code == ABS_HAT0Y) {
            DirectTranslate(xboxUInput,ev.type,ev.code,ev.value);
        }

        if (ev.code == ABS_GAS) {
            DirectTranslate(xboxUInput,ev.type,ABS_RZ,ev.value);

        }
        if (ev.code == ABS_BRAKE) {

            DirectTranslate(xboxUInput,ev.type,ABS_Z,ev.value);
        }
    }

    if (ev.type == EV_KEY) {



        //r4
        if (ev.code == BTN_Z) {
            printf("MACRO r4 pressed\n");
            SendMacroEvent(macroUinput,r4Key,ev.value);
        }
        //l4
        else if (ev.code == BTN_C) {
            printf("MACRO l4 pressed\n");

            SendMacroEvent(macroUinput,l4Key,ev.value);

        }

        printf("%d", ev.value);
        DirectTranslate(xboxUInput,ev.type,ev.code,ev.value);

    }
}

static struct libevdev * CreateVirtualDevice() {
    struct libevdev *xboxDev = libevdev_new();

    libevdev_set_name(xboxDev,"Virtual xbox controller ");
    libevdev_set_id_product( xboxDev,XBOX_PRODUCT_ID);
    libevdev_set_id_vendor(xboxDev,XBOX_VENDOR_ID);
    libevdev_set_id_version(xboxDev,0x0000);
    libevdev_set_id_bustype(xboxDev,0x03);



    struct input_absinfo stickRange;
    stickRange.maximum = 32767;
    stickRange.minimum = -32768;
    stickRange.value = 0;
    stickRange.flat = 128;
    stickRange.fuzz = 16;


    struct input_absinfo triggerRange;
    triggerRange.maximum = 255;
    triggerRange.minimum = 0;
    triggerRange.value = 0;
    triggerRange.flat = 0;
    triggerRange.fuzz = 0;

    struct input_absinfo dpadRange;
    dpadRange.maximum = 1;
    dpadRange.minimum = -1;
    dpadRange.value = 0;
    dpadRange.flat = 0;
    dpadRange.fuzz = 0;



    libevdev_enable_event_type(xboxDev,EV_ABS);
    //sticks
    libevdev_enable_event_code(xboxDev,EV_ABS,ABS_X,&stickRange);
    libevdev_enable_event_code(xboxDev,EV_ABS,ABS_Y,&stickRange);
    libevdev_enable_event_code(xboxDev,EV_ABS,ABS_RX,&stickRange);
    libevdev_enable_event_code(xboxDev,EV_ABS,ABS_RY,&stickRange);

    //triggers i think
    libevdev_enable_event_code(xboxDev,EV_ABS,ABS_Z,&triggerRange);
    libevdev_enable_event_code(xboxDev,EV_ABS,ABS_RZ,&triggerRange);

    //dpad
    libevdev_enable_event_code(xboxDev,EV_ABS,ABS_HAT0X,&dpadRange);
    libevdev_enable_event_code(xboxDev,EV_ABS,ABS_HAT0Y,&dpadRange);



    //buttons
    libevdev_enable_event_type(xboxDev,EV_KEY);
    libevdev_enable_event_code(xboxDev,EV_KEY,BTN_SOUTH,NULL);
    libevdev_enable_event_code(xboxDev,EV_KEY,BTN_NORTH,NULL);
    libevdev_enable_event_code(xboxDev,EV_KEY,BTN_WEST,NULL);
    libevdev_enable_event_code(xboxDev,EV_KEY,BTN_EAST,NULL);
    libevdev_enable_event_code(xboxDev,EV_KEY,BTN_SELECT,NULL);
    libevdev_enable_event_code(xboxDev,EV_KEY,BTN_START,NULL);
    libevdev_enable_event_code(xboxDev,EV_KEY,BTN_MODE,NULL);
    libevdev_enable_event_code(xboxDev,EV_KEY,BTN_THUMBL,NULL);
    libevdev_enable_event_code(xboxDev,EV_KEY,BTN_THUMBR,NULL);
    libevdev_enable_event_code(xboxDev,EV_KEY,BTN_TR,NULL);
    libevdev_enable_event_code(xboxDev,EV_KEY,BTN_TL,NULL);


    libevdev_enable_event_type(xboxDev, EV_SYN);
    libevdev_enable_event_code(xboxDev, EV_SYN, SYN_REPORT, NULL);

    return xboxDev;
}

int serverFd;
void StartServer() {

    char path[1024] ;
    getcwd( path,sizeof(path));

    strcat(path,"/sock.sock");

    int server = socket(AF_UNIX,SOCK_SEQPACKET,0);

    if (server == -1) {
        perror("Failed to create socket") ;
        exit(1);
    }

    struct sockaddr_un addr;
    addr.sun_family = AF_UNIX;
    strcpy( addr.sun_path,path);
    int len = sizeof(addr);

    bind(server,(struct sockaddr*) &addr,len);

    serverFd = server;
}

void HandleCommands() {

    //listen for cmds
    struct pollfd pollData;
    pollData.fd = serverFd;
    pollData.events = POLLIN;

    if (poll(&pollData,1,0) >0) {

        int client = accept(serverFd,NULL,NULL);

        if (client == -1) {
            perror("Failed to accept client");
            return;
        }


        char buff[128];
        int n;
        if ( (n = read(client,buff,sizeof(buff)) )> 0) {

            buff[n] = '\0';
            if ( strcmp(buff,"stop") == 0) {
                printf("Received message stop");
            }
        }
    }
}

void WritePidToFile() {

    char path[1024] ;
    getcwd( path,sizeof(path));
    strcat(path,"/8bitdtox.pid");

    FILE* f = fopen(path,"w");
    if (f == NULL) {
        perror("Failed to create file");
        exit(EXIT_FAILURE);
    }
    char s[32]; snprintf(s, sizeof s, "%d", getpid());
    fputs(s,f);
    fclose(f);
}

struct libevdev* macroDev;

struct libevdev_uinput *macroUinput;

void CreateMacroDevice(int l4,int r4) {
    macroDev = libevdev_new();
    libevdev_set_name(macroDev,"Virtual xbox controller ");
    libevdev_set_id_product( macroDev,0x0000);
    libevdev_set_id_vendor(macroDev,0x0000);
    libevdev_set_id_version(macroDev,0x0000);
    libevdev_set_id_bustype(macroDev,0x03);


    //macros
    libevdev_enable_event_type(macroDev,EV_KEY);
    if (l4 != -1)
        libevdev_enable_event_code(macroDev,EV_KEY,l4,NULL);
    if (r4 != -1)
        libevdev_enable_event_code(macroDev,EV_KEY,r4,NULL);


    libevdev_enable_event_type(macroDev, EV_SYN);
    libevdev_enable_event_code(macroDev, EV_SYN, SYN_REPORT, NULL);
    int err = libevdev_uinput_create_from_device(macroDev,LIBEVDEV_UINPUT_OPEN_MANAGED,&macroUinput);
    if (err!=0) {
        perror("Failed to create macro device");
        exit (EXIT_FAILURE);
    }


}

int main(int argc, char* argv[]) {

    if (argc != 3) {
        printf("Invalid no of inputs %d",argc);
        return EXIT_FAILURE;
    }

    WritePidToFile();

    int l4 = strtol(argv[1],NULL,10);
    int r4 = strtol(argv[2],NULL,10);

    printf("Starting 8bitdtox daemon with inputs : %d %d \n", l4, r4);

    struct libevdev *controller = GetDeviceByID(DINPUT_8BITDO_VENDOR_ID,DINPUT_8BITDO_PRODUCT_ID);

    if (controller == NULL) {
        struct libevdev *dInputDev = GetDeviceByID(XINPUT_8BITDO_VENDOR_ID,XINPUT_8BITDO_PRODUCT_ID);
        if (dInputDev != NULL) {
            libevdev_free(dInputDev);
            perror("8 Bit do is connected in xinput mode, change it to dinput\n");
        }else {
            perror("Failed to find 8 bitdo device\n");
        }
        return EXIT_FAILURE;
    }

    libevdev_grab(controller,LIBEVDEV_GRAB);

    struct libevdev *xboxDev = CreateVirtualDevice();
    CreateMacroDevice(l4,r4);

    struct libevdev_uinput *xboxUInput;
    int err = libevdev_uinput_create_from_device(xboxDev,LIBEVDEV_UINPUT_OPEN_MANAGED,&xboxUInput);

    if (err!=0) {
        perror("Failed to create virtual device");
        return EXIT_FAILURE;
    }

    printf("%d : %d : %s \n",libevdev_get_id_product(controller),libevdev_get_id_vendor(controller),libevdev_get_name(controller));

    setbuf(stdout, NULL);
    while (1) {
        TranslateDToX(controller, xboxUInput,macroUinput,l4,r4);

        //for now exit condition
       // if (ev.type == EV_KEY && ev.code == BTN_Z) {
       //     break;
       // }

    }

    libevdev_uinput_destroy(xboxUInput);
    libevdev_free(controller);
    libevdev_free(xboxDev);

}
