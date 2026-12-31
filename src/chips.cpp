/*
 * This code was taken and modified from termux-avrdude
 * <https://github.com/Vivek-Kumar-1907/termux-avrdude/issues>
 */

#include <iostream>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <termios.h> 
#include <sys/un.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <libusb-1.0/libusb.h>
#include <linux/usbdevice_fs.h>
#include <asm-generic/termbits-common.h>

#include "chips.hpp"
#include "utils.hpp"

void detect_chip_type(int usb_dev_fd) {
    struct usbdevfs_ioctl cmd;
    // Read device descriptor via control transfer
    std::uint8_t desc[18];
    struct usbdevfs_ctrltransfer ctrl;
    ctrl.bRequestType = 0x80;  // device to host, standard, device
    ctrl.bRequest = 0x06;      // GET_DESCRIPTOR
    ctrl.wValue = 0x0100;      // device descriptor
    ctrl.wIndex = 0;
    ctrl.wLength = 18;
    ctrl.timeout = 1000;
    ctrl.data = desc;
    
    if (ioctl(usb_dev_fd, USBDEVFS_CONTROL, &ctrl) < 0) {
        fprintf(stderr, "Could not read device descriptor\n");
        return;
    }
    
    // desc[8:9] = VID, desc[10:11] = PID (little endian)
    std::uint16_t vid = desc[8]  | (desc[9]  << 8);
    std::uint16_t pid = desc[10] | (desc[11] << 8);
    
    // fprintf(stderr, "Detected VID:PID %04X:%04X\n", vid, pid);
    
    if      (vid == 0x0403)                    g_chip = CHIP_FTDI;
    // CH340 / CH341 / CH9102
    else if (vid == 0x1A86 && pid == 0x7523) { g_chip = CHIP_CH340;  // CH340G
    } else if (vid == 0x1A86 && pid == 0x5523) { g_chip = CHIP_CH340;  // CH341
    } else if (vid == 0x1A86 && pid == 0x55D4) { g_chip = CHIP_CH340;  // CH9102
    } else if (vid == 0x1A86 && pid == 0x7522) { g_chip = CHIP_CH340;  // CH340B

    // CP210x (Silicon Labs)
    } else if (vid == 0x10C4 && pid == 0xEA60) { g_chip = CHIP_CP210X; // CP2102
    } else if (vid == 0x10C4 && pid == 0xEA70) { g_chip = CHIP_CP210X; // CP2105
    } else if (vid == 0x10C4 && pid == 0xEA71) { g_chip = CHIP_CP210X; // CP2108
    } else if (vid == 0x10C4 && pid == 0xEA61) { g_chip = CHIP_CP210X; // CP2103
    } else if (vid == 0x10C4 && pid == 0xEA63) { g_chip = CHIP_CP210X; // CP2104

    // CDC-ACM (Official Arduino boards with native USB)
    } else if (vid == 0x2341 && pid == 0x0069) { g_chip = CHIP_CDCACM; // Uno R4 Minima
    } else if (vid == 0x2341 && pid == 0x0068) { g_chip = CHIP_CDCACM; // Uno R4 WiFi
    } else if (vid == 0x2341 && pid == 0x0036) { g_chip = CHIP_CDCACM; // Leonardo
    } else if (vid == 0x2341 && pid == 0x0037) { g_chip = CHIP_CDCACM; // Micro
    } else if (vid == 0x2341 && pid == 0x003B) { g_chip = CHIP_CDCACM; // Due (programming port)
    } else if (vid == 0x2341 && pid == 0x003D) { g_chip = CHIP_CDCACM; // Due (native port)
    } else if (vid == 0x2341 && pid == 0x0042) { g_chip = CHIP_CDCACM; // Mega 2560 R3 (CDC)
    } else if (vid == 0x2341 && pid == 0x0043) { g_chip = CHIP_CDCACM; // Uno R3 (CDC variant)

    // SparkFun Pro Micro / Qduino
    } else if (vid == 0x1B4F && pid == 0x9205) { g_chip = CHIP_CDCACM; // Pro Micro 3.3V
    } else if (vid == 0x1B4F && pid == 0x9206) { g_chip = CHIP_CDCACM; // Pro Micro 5V
    } else if (vid == 0x1B4F && pid == 0x0015) { g_chip = CHIP_CDCACM; // Qduino Mini

    // Adafruit (CDC-ACM)
    } else if (vid == 0x239A) {                  g_chip = CHIP_CDCACM; // all Adafruit boards
    } else if (vid == 0x16C0 && pid == 0x0483) { g_chip = CHIP_CDCACM; }

    else {

        LOG << "Unknown chip, defaulting to CH340 protocol\n";
        g_chip = CHIP_CH340;
    }

    const char* names[] = {"FTDI", "CH340", "CP210X", "CDC-ACM", "UNKNOWN"};
    LOG << "Chip: %s\n" << names[g_chip];
}
