# <img src="assets/logo.png" width="96" align="middle" alt=""> Ultracoman

[简体中文](README.zh-CN.md)

A Linux serial terminal in C. It sends stdin to the port, received bytes to stdout and errors to stderr.

```sh
make
./build/ultracoman /dev/ttyUSB0 115200
```

The port uses 8N1 without flow control at 9600, 19200, 38400, 57600 or 115200 baud.

Press `Ctrl+]` to quit. File and pipe input is sent verbatim until EOF. Record output with `> log.bin`.

`make test` runs Python 3 pseudo-terminal tests.
