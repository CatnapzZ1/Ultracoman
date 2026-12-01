#include "ultracoman/serial.h"

#include <errno.h>
#include <fcntl.h>
#include <termios.h>
#include <unistd.h>

int serial_open(const SerialOptions *options, struct termios *saved) {
  /* Avoid waiting for carrier detect before we can enable CLOCAL. */
  int fd = open(options->device, O_RDWR | O_NOCTTY | O_NONBLOCK);

  if (fd < 0) {
    return -1;
  }

  /* A closed standard stream must not turn into a second serial endpoint. */
  if (fd <= STDERR_FILENO) {
    int serial_fd = fcntl(fd, F_DUPFD, STDERR_FILENO + 1);
    if (serial_fd < 0) {
      goto error;
    }
    close(fd);
    fd = serial_fd;
  }

  if (tcgetattr(fd, saved) < 0) {
    goto error;
  }

  struct termios tty = *saved;
  cfmakeraw(&tty);
  tty.c_iflag &= ~(IXOFF | IXANY);

  if (cfsetispeed(&tty, options->speed) < 0 ||
      cfsetospeed(&tty, options->speed) < 0) {
    goto error;
  }

  tty.c_cflag &= ~(CSIZE | PARENB | CSTOPB);
  tty.c_cflag |= CS8 | CREAD | CLOCAL;
#ifdef CRTSCTS
  tty.c_cflag &= ~CRTSCTS;
#endif

  tty.c_cc[VMIN] = 1;
  tty.c_cc[VTIME] = 0;

  /* Keep the existing read/write loop in blocking mode. */
  int flags = fcntl(fd, F_GETFL);
  if (flags < 0 || fcntl(fd, F_SETFL, flags & ~O_NONBLOCK) < 0) {
    goto error;
  }

  if (tcsetattr(fd, TCSANOW, &tty) < 0) {
    goto error;
  }

  return fd;

error: {
  int saved_error = errno;

  close(fd);

  errno = saved_error;
}

  return -1;
}

int serial_close(int fd, const struct termios *saved) {
  /* Transmit queued bytes at the session's baud rate before restoring it. */
  int result;
  do {
    result = tcsetattr(fd, TCSADRAIN, saved);
  } while (result < 0 && errno == EINTR);

  if (result < 0) {
    int saved_errno = errno;
    close(fd);
    errno = saved_errno;
    return -1;
  }
  return close(fd);
}
