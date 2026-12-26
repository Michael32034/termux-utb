
/*
 *  @file ptyserial.cpp
 *  This example attaches a pseudo-tty to a given USB-UART device
 */
/* This file is part of USBUART Library. http://hutorny.in.ua/projects/usbuart
 *
 * Copyright (C) 2016 Eugene Hutorny <eugene@hutorny.in.ua>
 *
 * The USBUART Library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public License v2
 * as published by the Free Software Foundation;
 *
 * The USBUART Library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with the USBUART Library; if not, see
 * <http://www.gnu.org/licenses/gpl-2.0.html>.
 */
/*
 * This file was taken and modified from termux-avrdude
 * <https://github.com/Vivek-Kumar-1907/termux-avrdude>
 */

#include <cstdlib>
#include <string>
#include <cstdio>
#include <cstdio>
#include <cstring>
#include <signal.h>
#include <unistd.h>
#include <stdlib.h>
#include <pty.h>
#include <fcntl.h>
#include <string>
#include <sys/wait.h>
#include "usbuart.h"

#include <linux/usbdevice_fs.h>
#include <sys/ioctl.h>
#include <termios.h> 
#include <libusb-1.0/libusb.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <asm-generic/termbits-common.h>
#include "ctrlwrapper.hpp"
#include "chips.hpp"

#define CONTROL_SOCK "/data/data/com.termux/files/home/.ptyserial.sock"
#ifndef USBDEVFS_DETACH_DRIVER
#define USBDEVFS_DETACH_DRIVER _IOW('U', 22, struct usbdevfs_ioctl)
#endif


using namespace usbuart;
static bool terminated = false;

static void doexit(int signal) {
	terminated = true;
}

struct socket_args {
    int sockfd;
    int usb_dev_fd;
};

void *socket_listener(void* arg) {
    socket_args *a = (socket_args*)arg;
    int sockfd = a->sockfd;
    int usb_dev_fd = a->usb_dev_fd;
    
    while (!terminated) {
        // Accept with timeout so we can check terminated flag
        fd_set fds;
        FD_ZERO(&fds);
        FD_SET(sockfd, &fds);
        struct timeval tv = {1, 0}; // 1 second timeout
        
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
fprintf(stderr, "Chip type: %d (0=FTDI 1=CH340 2=CP210X)\n", g_chip);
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
    fprintf(stderr, "AVR reset done\n");
}

if (strstr(buf, "RESET_ESP32")) {
    set_dtr_rts(usb_dev_fd, 0, 1);
    usleep(100000);
    set_dtr_rts(usb_dev_fd, 1, 0);
    usleep(50000);
    set_dtr_rts(usb_dev_fd, 0, 0);
    usleep(50000);
    fprintf(stderr, "ESP32 bootloader reset done\n");
}

if (strstr(buf, "RESET_ESP8266")) {
    set_dtr_rts(usb_dev_fd, 0, 1);
    usleep(100000);
    set_dtr_rts(usb_dev_fd, 1, 0);
    usleep(100000);
    set_dtr_rts(usb_dev_fd, 0, 1);
    fprintf(stderr, "ESP8266 bootloader reset done\n");
}
    }
    
    return NULL;
}


void create_symlink(const char* parent, const std::string& link) {
    if (!link.empty()) {
        symlink(parent, link.c_str());
    }
}

void cleanup_symlink(const std::string& link) {
    if (!link.empty()) {
		fprintf(stderr,"Cleanup: %i\n",1);
        unlink(link.c_str());
    }
}

void show_err(int err) {
	fprintf(stderr,"err(%d)==%s\n", err, strerror(err));
}

static inline bool is_good(int status) noexcept {
	return status == status_t::alles_gute;
}

static inline bool is_usable(int status) noexcept {
	return	status == (status_t::usb_dev_ok | status_t::read_pipe_ok)  ||
			status == (status_t::usb_dev_ok | status_t::write_pipe_ok) ||
			status ==  status_t::alles_gute;
}

int main(int argc, char** argv) {
	channel chnl = bad_channel;
	int master = -1;
	int slave = -1;

	if( argc < 2 ) {
		fprintf(stderr,"Usage: termux-usb -e '%s  <command> [command arguments]' <usb device address>\n",argv[0]);
		return -1;
	}

	const char* usb_fd_arg_str = argv[argc-1];
	int usb_dev_fd = -1;
    try {
        usb_dev_fd = std::stoi(usb_fd_arg_str);
    } catch (const std::invalid_argument& ia) {
        fprintf(
            stderr,
            "Error: Invalid USB file descriptor argument %s. Not a number.\n",
            usb_fd_arg_str
        );
        return EXIT_FAILURE;
    } catch (const std::out_of_range& oor) {
        fprintf(
            stderr,
            "Error: USB file descriptor argument %s out of range.\n",
            usb_fd_arg_str
        );
        return EXIT_FAILURE;
    }

    if (usb_dev_fd < 0) { 
        fprintf(stderr,"Error: Invalid USB file descriptor value parsed: %d (must be non-negative).\n",usb_dev_fd);
        return EXIT_FAILURE;
    }


    pid_t pid = openpty(&master, &slave, NULL, NULL, NULL);
    if (pid < 0) {
      perror("Could not create pty");
      return EXIT_FAILURE;
    }
    
    const char* home = getenv("HOME");
    std::string link = std::string(home) + "/.ptyport";
    create_symlink(ptsname(master), link);
    fprintf(stderr, "PTY created: %s\n", link.c_str());
    
    chnl.fd_read = master;
    chnl.fd_write = master;
    
    context::setloglevel(loglevel_t::error);
    
    context ctx;
    int res, status = 0;
    // --- START CLOCAL SETTINGS ---
    // Assuming 'master' is your PTY file descriptor
    struct termios tty;
    if (tcgetattr(master, &tty) == 0) {
        cfmakeraw(&tty);           // The magic bullet: forces pure binary bypass
        tty.c_cflag &= ~CSTOPB;    // 1 stop bit
        tty.c_cflag &= ~CRTSCTS;   // Disable hardware flow control
        tty.c_cflag |= (CLOCAL | CREAD); // Ignore modem controls, enable reading
        tty.c_cc[VMIN]  = 1;       // Block until at least 1 byte is read
        tty.c_cc[VTIME] = 0;       // No read timeout
        tcsetattr(master, TCSANOW, &tty);
        fprintf(stderr, "PTY configured with CLOCAL (Blind Mode) enabled.\n");
    } else {
         fprintf(stderr, "Warning: Failed to get PTY attributes.\n");
    }
    // ==========================================
    // 1. KICK ANDROID OFF THE FTDI CHIP
    // ==========================================
    struct usbdevfs_ioctl disconnect;
     disconnect.ifno = 0;
     disconnect.ioctl_code = USBDEVFS_DISCONNECT;
     disconnect.data = NULL;
     if(ioctl(usb_dev_fd, USBDEVFS_IOCTL, &disconnect) < 0){
        fprintf(stderr, "Detach failed : %s\n", strerror(errno)); 
     }
     else{
        fprintf(stderr, "Kernel driver detached successfully.\n");
     }

     int iface = 0;
     if(0){
     if(ioctl(usb_dev_fd, USBDEVFS_CLAIMINTERFACE, &iface) < 0){
        fprintf(stderr, "Claim interface: %s\n", strerror(errno));
     }
     else{
        fprintf(stderr, "Interface claimed via ioctl. \n");
     }
     }
    // ==========================================
    // 2. SETUP SERIAL PARAMS & ATTACH
    // ==========================================
    usbuart::eia_tia_232_info pi;
    pi.baudrate = 115200;
    pi.databits = 8;
    pi.stopbits = static_cast<usbuart::stop_bits_t>(0);
    pi.parity  = static_cast<usbuart::parity_t>(0);
    detect_chip_type(usb_dev_fd); 
    // Let the library claim the interface naturally! No manual ioctl claims here.
    res = ctx.attach(usb_dev_fd, (uint8_t)iface, chnl, pi);
    if (res < 0) {
        fprintf(stderr, "FATAL: Attach failed with code: %d\n", res);
    } else {
         fprintf(stderr, "USB Attached successfully! Bridge is NOW OPEN.\n");
         FILE* rf = fopen("/data/data/com.termux/files/home/bridge_ready.txt", "w");
         if(rf){
             fprintf(rf, "ready\n");
             fclose(rf);
         }
    }
    // ==========================================
    // 3. FTDI DTR AUTO-RESET FOR ARDUINO
    // ==========================================
    fprintf(stderr, "Triggering FTDI DTR Reset...\n");
    set_dtr_rts(usb_dev_fd, 0, 0);
    usleep(100000);
    set_dtr_rts(usb_dev_fd, 1, 1);

    
    // Setup control socket
    int sockfd = setup_control_socket();

    // Launch socket listener thread
    socket_args sargs = { sockfd, usb_dev_fd, &terminated };
    pthread_t sock_thread;
    pthread_create(&sock_thread, NULL, socket_listener, &sargs);
    
    fprintf(stderr, "Arduino Reset! Ready for avrdude.\n");
    // ==========================================


	signal(SIGINT, doexit);
	signal(SIGQUIT, doexit);
    signal(SIGCHLD,doexit);

	int count_down = 10;
	int timeout = 0;

	while(!terminated && (res=ctx.loop(timeout)) >= -error_t::no_channel) {
        status = ctx.status(chnl);
        if( ! is_usable(status = ctx.status(chnl)) ){ 
            fprintf(stderr, "Channel no longer usable, status=%d\n", status);
            break;
        };
		if( res == -error_t::no_channel || ! is_good(status) ) {
			timeout = 100;
			fprintf(stderr,"Channel error:%d. Status=%d.\n",res,status);
			if( --count_down <= 0 ) break;
		}
	}
	signal(SIGINT, SIG_DFL);
	signal(SIGQUIT, SIG_DFL);
	signal(SIGCHLD, SIG_DFL);
	kill(pid, SIGTERM);

	cleanup_symlink(link);

	fprintf(stderr,"USB status %d res %d\n", status, res);
	ctx.close(chnl);
	res = ctx.loop(1000);
	if( res < -error_t::no_channel ) {
		fprintf(stderr,"Terminated with error %d\n",-res);
	} else
		res = 0;

	close(master);

	return res;
}
