#ifndef ULTRACOMAN_CONFIG_H
#define ULTRACOMAN_CONFIG_H

#include <termios.h>

typedef struct {
  const char *device;
  speed_t speed;
} SerialOptions;

typedef struct {
  SerialOptions serial;
  unsigned char quit_key;
} AppConfig;
#endif // !ULTRACOMAN_CONFIG_H
