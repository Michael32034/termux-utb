#pragma once

#include <atomic>

struct socket_args {
    int sockfd;
    int usb_dev_fd;
    std::atomic_bool* terminated;
};

void *socket_listener(void* arg);
