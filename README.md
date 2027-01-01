## termux-utb

`termux-utb` (usb-to-tty bridge) is a userspace compatibility driver that exposes usb devices
through a pty interface and emulates tty-specific operations required by applications such as
`avrdude`.

Most of the code was taken from [Vivek-Kumar-1907 termux-avrdude](https://github.com/Vivek-Kumar-1907/termux-avrdude). I express my gratitude.

### Installing

1. Install and configure [Termux:API](https://github.com/termux/termux-api)
   - Best to install from the Fdroid app store [here](https://f-droid.org/packages/com.termux.api)
   - Configure from the termux side:
     ```
     pkg install termux-api
     ```
2. ```
   pkg i git make clang ndk-sysroot
   ```
3. ```
   git clone https://github.com/Michael32034/termux-utb
   ```
4. ```
   make config
   ```
5. ```
   make install
   ```

### Using

Example:

1. [Termux Avrdude](https://github.com/Michael32034/termux-avrdude)
