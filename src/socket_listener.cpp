#include <iostream>
#include <cstdio>
#include <unistd.h>
#include <sys/socket.h>

#include "ctrlwrapper.hpp"
#include "chips.hpp"
#include "socket_listener.hpp"
#include "utils.hpp"


void *socket_listener(void* arg) {
    socket_args *a = (socket_args*)arg;
    int sockfd = a->sockfd;
    int usb_dev_fd = a->usb_dev_fd;
    
    while (!*a->terminated) {
        fd_set fds;
        FD_ZERO(&fds);
        FD_SET(sockfd, &fds);
        struct timeval tv = {1, 0};
        
        int ready = select(sockfd+1, &fds, NULL, NULL, &tv);
        if (ready <= 0) continue;
        
        int client = accept(sockfd, NULL, NULL);
        if (client < 0) continue;
        
        // Read command
        char buf[64];
        memset(buf, 0, sizeof(buf));
        int n = read(client, buf, sizeof(buf)-1);
        close(client);
        
        if (n <= 0) continue;
        
        // Parse command
        // Format: "DTR=0,RTS=1"
        int dtr = -1, rts = -1;
        char* dtr_pos = strstr(buf, "DTR=");
        char* rts_pos = strstr(buf, "RTS=");
        
        if (dtr_pos) dtr = atoi(dtr_pos + 4);
        if (rts_pos) rts = atoi(rts_pos + 4);
        
        if (dtr >= 0 && rts >= 0) {
            set_dtr_rts(usb_dev_fd, dtr, rts);
        }
        if (strstr(buf, "RESET_AVR")) {
            LOG << "Chip type: " << g_chip << "(0=FTDI 1=CH340 2=CP210X)\n";
            if (g_chip == CHIP_CH340) {
                set_dtr_rts(usb_dev_fd, 0, 0);
                usleep(250000);
                set_dtr_rts(usb_dev_fd, 1, 1);
            }
            else if(g_chip == CHIP_CDCACM) {
                set_dtr_rts(usb_dev_fd, 0, 0);
                usleep(50000);
                set_dtr_rts(usb_dev_fd, 1, 1);

            }
            else {
                // FTDI and CP210x
                set_dtr_rts(usb_dev_fd, 0, 0);
                usleep(50000);
                set_dtr_rts(usb_dev_fd, 1, 1);
            }
            LOG << "AVR reset done\n";
        }

        if (strstr(buf, "RESET_ESP32")) {
            set_dtr_rts(usb_dev_fd, 0, 1);
            usleep(100000);
            set_dtr_rts(usb_dev_fd, 1, 0);
            usleep(50000);
            set_dtr_rts(usb_dev_fd, 0, 0);
            usleep(50000);
            LOG << "ESP32 bootloader reset done\n";
        }

        if (strstr(buf, "RESET_ESP8266")) {
            set_dtr_rts(usb_dev_fd, 0, 1);
            usleep(100000);
            set_dtr_rts(usb_dev_fd, 1, 0);
            usleep(100000);
            set_dtr_rts(usb_dev_fd, 0, 1);
            LOG << "ESP8266 bootloader reset done\n";
        }
    }
    
    return NULL;
}
