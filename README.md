<img src="assets/logo.png" width="96" alt="">

# Ultracoman

[简体中文](README.zh-CN.md)

A Linux serial terminal in C. It sends stdin to the port and writes received bytes to stdout. Errors go to stderr.

```sh
make
./build/ultracoman /dev/ttyUSB0 115200
```

The port uses 8N1 without flow control at 9600, 19200, 38400, 57600 or 115200 baud.

Press `Ctrl+]` to quit. File and pipe input is sent verbatim until EOF. Use `> log.bin` to record output.

`make test` runs Python 3 pseudo-terminal tests.
