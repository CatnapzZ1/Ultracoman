#include "ultracoman/terminal.h"

#include <errno.h>
#include <signal.h>
#include <termios.h>
#include <unistd.h>

static struct termios saved_terminal;
static volatile sig_atomic_t raw_mode_enabled;

int terminal_enter_raw(void) {
  if (tcgetattr(STDIN_FILENO, &saved_terminal) < 0) {
    return -1;
  }

  struct termios raw = saved_terminal;

  cfmakeraw(&raw);
  raw.c_iflag &= ~(IXOFF | IXANY);

  if (tcsetattr(STDIN_FILENO, TCSANOW, &raw) < 0) {
    return -1;
  }

  raw_mode_enabled = 1;

  return 0;
}

int terminal_restore(void) {
  if (!raw_mode_enabled) {
    return 0;
  }

  int result;
  do {
    result = tcsetattr(STDIN_FILENO, TCSANOW, &saved_terminal);
  } while (result < 0 && errno == EINTR);

  if (result == 0) {
    raw_mode_enabled = 0;
  }
  return result;
}
