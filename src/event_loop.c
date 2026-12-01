#include "ultracoman/event_loop.h"
#include "ultracoman/io.h"

#include <errno.h>
#include <poll.h>
#include <string.h>
#include <unistd.h>

int event_loop_run(int serial_fd, int quit_key) {
  struct pollfd fds[2] = {
      {.fd = serial_fd, .events = POLLIN},
      {.fd = STDIN_FILENO, .events = POLLIN},
  };

  for (;;) {
    int result = poll(fds, 2, -1);

    if (result < 0) {
      if (errno == EINTR) {
        continue;
      }

      return -1;
    }

    for (size_t i = 0; i < 2; i++) {
      short events = fds[i].revents;
      if (events & POLLNVAL) {
        errno = EBADF;
        return -1;
      }
      /* A hung-up peer can still have buffered data to read. */
      if (!(events & POLLIN)) {
        if (events & POLLHUP) {
          return 0;
        }
        if (events & POLLERR) {
          errno = EIO;
          return -1;
        }
        continue;
      }

      unsigned char buf[4096];
      ssize_t n = read(fds[i].fd, buf, sizeof(buf));
      if (n < 0) {
        if (errno == EINTR) {
          continue;
        }
        return -1;
      }
      if (n == 0) {
        return 0;
      }

      int output = STDOUT_FILENO;
      const unsigned char *quit = NULL;
      if (fds[i].fd == STDIN_FILENO) {
        output = serial_fd;
        if (quit_key >= 0) {
          quit = memchr(buf, quit_key, (size_t)n);
        }
      }
      size_t len = quit ? (size_t)(quit - buf) : (size_t)n;
      if (io_write_all(output, buf, len) < 0) {
        return -1;
      }
      if (quit) {
        return 0;
      }
    }
  }
}
