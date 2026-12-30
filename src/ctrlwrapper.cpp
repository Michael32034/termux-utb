/*
 * This code was taken and modified from termux-avrdude
 * <https://github.com/Vivek-Kumar-1907/termux-avrdude/issues>
 */

#include <cstdio>
#include <unistd.h>
#include <sys/un.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <linux/usbdevice_fs.h>

#include "ctrlwrapper.hpp"
#include "chips.hpp"


int setup_control_socket() {
    int sockfd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (sockfd < 0) {
        perror("socket");
        return -1;
    }
    
    struct sockaddr_un addr;
    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, CONTROL_SOCK, sizeof(addr.sun_path)-1);
    
    // Remove stale socket from previous run
    unlink(CONTROL_SOCK);
    
    if (bind(sockfd, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        perror("bind");
        close(sockfd);
        return -1;
    }
    
    if (listen(sockfd, 5) < 0) {
        perror("listen");
        close(sockfd);
        return -1;
    }
    
    fprintf(stderr, "Control socket ready at %s\n", CONTROL_SOCK);
    return sockfd;
}

void set_dtr_rts_ch340(int usb_dev_fd, int dtr, int rts) {
    struct usbdevfs_ctrltransfer ctrl;
    ctrl.bRequestType = 0x40;
    ctrl.bRequest = 0xA4;
    ctrl.wIndex = 0;
    ctrl.wLength = 0;
    ctrl.timeout = 1000;
    ctrl.data = NULL;

    // CH340 wValue: bits are active LOW
    // bit 5 = RTS (0 = asserted)
    // bit 6 = DTR (0 = asserted)
    uint16_t val = 0x00FF;
    if (!dtr) val &= ~(1 << 6);  // assert DTR (active low)
    if (!rts) val &= ~(1 << 5);  // assert RTS (active low)
    ctrl.wValue = val;

    if (ioctl(usb_dev_fd, USBDEVFS_CONTROL, &ctrl) < 0) {
        fprintf(stderr, "CH340 modem ctrl failed: %s\n", strerror(errno));
    } else {
        fprintf(stderr, "CH340 DTR=%d RTS=%d (wValue=0x%04X)\n", dtr, rts, val);
    }
}

void set_dtr_rts_cp210x(int usb_dev_fd, int dtr, int rts) {
    // CP210x uses bRequest=0x07 for modem control
    struct usbdevfs_ctrltransfer ctrl;
    ctrl.bRequestType = 0x41;
    ctrl.bRequest = 0x07;  // SET_MHS
    ctrl.wIndex = 0;
    ctrl.wLength = 0;
    ctrl.timeout = 1000;
    ctrl.data = NULL;
    
    // bits 0-1 = DTR/RTS values, bits 8-9 = masks
    uint16_t val = 0;
    val |= (1 << 8);  // DTR mask
    val |= (1 << 9);  // RTS mask
    if (dtr) val |= (1 << 0);
    if (rts) val |= (1 << 1);
    ctrl.wValue = val;
    
    if (ioctl(usb_dev_fd, USBDEVFS_CONTROL, &ctrl) < 0) {
        fprintf(stderr, "CP210x modem ctrl failed: %s\n", strerror(errno));
    }
}

void set_dtr_rts_ftdi(int usb_dev_fd, int dtr, int rts) {
    struct usbdevfs_ctrltransfer ctrl;
    ctrl.bRequestType = 0x40;
    ctrl.bRequest = 0x01;
    ctrl.wIndex = 0;
    ctrl.wLength = 0;
    ctrl.timeout = 1000;
    ctrl.data = NULL;
    
    // DTR
    ctrl.wValue = dtr ? 0x0101 : 0x0100;
    ioctl(usb_dev_fd, USBDEVFS_CONTROL, &ctrl);
    
    // RTS
    ctrl.wValue = rts ? 0x0202 : 0x0200;
    ioctl(usb_dev_fd, USBDEVFS_CONTROL, &ctrl);
    
    fprintf(stderr, "DTR=%d RTS=%d\n", dtr, rts);
}

void set_dtr_rts_cdcacm(int usb_dev_fd, int dtr, int rts) {
    // CDC-ACM SET_CONTROL_LINE_STATE
    // bRequestType = 0x21 (class, interface, host to device)
    // bRequest = 0x22 (SET_CONTROL_LINE_STATE)
    // wValue bit 0 = DTR, bit 1 = RTS
    struct usbdevfs_ctrltransfer ctrl;
    ctrl.bRequestType = 0x21;
    ctrl.bRequest = 0x22;
    ctrl.wIndex = 0;
    ctrl.wLength = 0;
    ctrl.timeout = 1000;
    ctrl.data = NULL;

    uint16_t val = 0;
    if (dtr) val |= (1 << 0);
    if (rts) val |= (1 << 1);
    ctrl.wValue = val;

    if (ioctl(usb_dev_fd, USBDEVFS_CONTROL, &ctrl) < 0) {
        fprintf(stderr, "CDC-ACM modem ctrl failed: %s\n", strerror(errno));
    }
}

// Unified dispatcher
void set_dtr_rts(int usb_dev_fd, int dtr, int rts) {
    fprintf(stderr, "DTR=%d RTS=%d\n", dtr, rts);
    switch (g_chip) {
        case CHIP_FTDI:   set_dtr_rts_ftdi(usb_dev_fd, dtr, rts);   break;
        case CHIP_CH340:  set_dtr_rts_ch340(usb_dev_fd, dtr, rts);  break;
        case CHIP_CP210X: set_dtr_rts_cp210x(usb_dev_fd, dtr, rts); break;
        case CHIP_CDCACM: set_dtr_rts_cdcacm(usb_dev_fd, dtr, rts); break;
        default:          set_dtr_rts_ftdi(usb_dev_fd, dtr, rts);   break;
    }
}
