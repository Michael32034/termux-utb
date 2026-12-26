# This file contains code taken from Termux-serial-tty
# <https://github.com/MarkWllms/Termux-serial-tty>
BUILD-DIR := build/
SRC := src/

CXX := $(if $(V),,@)$(PREFIX)/bin/clang++$(SUFFIX)
LD  := $(if $(V),,@)$(PREFIX)/bin/clang++$(SUFFIX)

CPPFLAGS +=     \
	-Iinclude   \
	-std=c++14  \

build: termux-utb

./third-party/Termux-serial-tty/libusbuart.so:
	$(MAKE) -C ./third-party/Termux-serial-tty/ all
	mv ./third-party/Termux-serial-tty/bin/libusbuart.so "$(PREFIX)/lib/"

$(BUILD-DIR)/termux-utb.o: $(SRC)/termux-utb.cpp
	@echo "  Compiling" $(notdir $<)
	@mkdir -p $(BUILD-DIR)
	$(CXX) $(CPPFLAGS) -c -o $@ $<

$(BUILD-DIR)/ctrlwrapper.o: $(SRC)/ctrlwrapper.cpp
	@echo "  Compiling" $(notdir $<)
	@mkdir -p $(BUILD-DIR)
	$(CXX) $(CPPFLAGS) -c -o $@ $<


$(BUILD-DIR)/chips.o: $(SRC)/chips.cpp
	@echo "  Compiling" $(notdir $<)
	@mkdir -p $(BUILD-DIR)
	$(CXX) $(CPPFLAGS) -c -o $@ $<

$(BUILD-DIR)/socket_listener.o: $(SRC)/socket_listener.cpp
	@echo "  Compiling" $(notdir $<)
	@mkdir -p $(BUILD-DIR)
	$(CXX) $(CPPFLAGS) -c -o $@ $<

termux-utb: $(BUILD-DIR)/termux-utb.o $(BUILD-DIR)/ctrlwrapper.o $(BUILD-DIR)/chips.o $(BUILD-DIR)/socket_listener.o
	@echo "  Linking" $(notdir $@)
	$(LD) $(LDFLAGS)  -o $@ $^ -L./third-party/Termux-serial-tty/bin/ -lusbuart -lusb-1.0 $(shell pkg-config --libs libusb-1.0) 

install: ./third-party/Termux-serial-tty/libusbuart.so termux-utb
	mv ./termux-utb "$(HOME)/.local/bin/"

uninstall:
	rm -f "$(PREFIX)/lib/libusbuart.so"
	rm -f "$(HOME)/.local/bin/termux-utb"

config:
	@echo "Configurating..."
	mkdir -p third-party
	[ -d "./third-party/Termux-serial-tty/" ] || \
		git clone https://github.com/MarkWllms/Termux-serial-tty third-party/Termux-serial-tty
	@echo "Success"

clean:
	rm -f "./termux-utb"
	rm -rf "./build"
