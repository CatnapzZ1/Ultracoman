# <img src="assets/logo.png" width="96" align="middle" alt=""> Ultracoman

[English](README.md)

Ultracoman 是用 C 编写的 Linux 串口工具。标准输入的字节发往串口，收到的字节写到标准输出，错误信息写到标准错误。

```sh
make
./build/ultracoman /dev/ttyUSB0 115200
```

把设备路径和波特率换成实际值。串口使用 8N1，关闭流控，支持 9600、19200、38400、57600、115200 波特。

交互时按 `Ctrl+]` 退出。从文件或管道输入的字节原样发送，读到 EOF 后退出。要保存收到的数据，可在命令末尾加 `> log.bin`。

运行 `make test` 可用 Python 3 和伪终端测试串口收发。
