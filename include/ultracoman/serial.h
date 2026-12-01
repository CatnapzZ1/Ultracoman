#ifndef ULTRACOMAN_SERIAL_H
#define ULTRACOMAN_SERIAL_H

#include "ultracoman/config.h"

#include <termios.h>

int serial_open(const SerialOptions *options, struct termios *saved);
int serial_close(int fd, const struct termios *saved);

#endif // !ULTRACOMAN_SERIAL_H
