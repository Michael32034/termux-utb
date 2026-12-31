#pragma once
#include <string>
#include <unistd.h>

#include "usbuart.h"

inline bool& debug_flag() {
    static bool flag = false;
    return flag;
}

#define debug (debug_flag())
#define LOG if (debug) std::cerr

static inline void create_symlink(const char* parent, const std::string& link) {
    if (!link.empty()) {
        symlink(parent, link.c_str());
    }
}

inline void cleanup_symlink(const std::string& link) {
    if (!link.empty()) {
		fprintf(stderr,"Cleanup: %i\n",1);
        unlink(link.c_str());
    }
}

inline void show_err(int err) {
	fprintf(stderr,"err(%d)==%s\n", err, strerror(err));
}

static inline bool is_good(int status) noexcept {
	return status == usbuart::status_t::alles_gute;
}

static inline bool is_usable(int status) noexcept {
	return	status == (usbuart::status_t::usb_dev_ok | usbuart::status_t::read_pipe_ok)  ||
			status == (usbuart::status_t::usb_dev_ok | usbuart::status_t::write_pipe_ok) ||
			status ==  usbuart::status_t::alles_gute;
}
