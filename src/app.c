#include "ultracoman/app.h"
#include "ultracoman/cli.h"
#include "ultracoman/config.h"
#include "ultracoman/event_loop.h"
#include "ultracoman/serial.h"
#include "ultracoman/terminal.h"

#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

static struct termios saved_serial;
static volatile sig_atomic_t serial_fd = -1;

/* Use only async-signal-safe calls, including when a write is blocked. */
static void restore_and_exit(int signo) {
  terminal_restore();
  if (serial_fd >= 0) {
    tcsetattr(serial_fd, TCSANOW, &saved_serial);
  }
  _exit(128 + signo);
}

static int prepare_signals(sigset_t *previous) {
  const int signals[] = {SIGHUP, SIGINT, SIGQUIT, SIGTERM, SIGPIPE};
  struct sigaction action = {.sa_handler = restore_and_exit};
  sigfillset(&action.sa_mask);
  sigset_t blocked;
  sigemptyset(&blocked);
  for (size_t i = 0; i < sizeof(signals) / sizeof(signals[0]); i++) {
    struct sigaction inherited;
    if (sigaction(signals[i], NULL, &inherited) < 0) {
      return -1;
    }
    if (inherited.sa_handler == SIG_IGN) {
      continue;
    }
    if (sigaction(signals[i], &action, NULL) < 0) {
      return -1;
    }
    sigaddset(&blocked, signals[i]);
  }
  /* Keep signals pending until both original terminal modes are saved. */
  return sigprocmask(SIG_BLOCK, &blocked, previous);
}

int app_run(int argc, char **argv) {
  AppConfig config;

  CliResult cli_result = cli_parse(argc, argv, &config);

  if (cli_result == CLI_HELP) {
    cli_print_usage(stdout, argv[0]);
    return 0;
  }

  if (cli_result == CLI_ERROR) {
    cli_print_usage(stderr, argv[0]);
    return 1;
  }

  sigset_t previous;
  if (prepare_signals(&previous) < 0) {
    perror("signals");
    return 1;
  }

  int interactive = isatty(STDIN_FILENO);
  const char *operation = config.serial.device;
  int error = 0;
  serial_fd = serial_open(&config.serial, &saved_serial);
  if (serial_fd < 0) {
    error = errno;
  } else if (interactive && terminal_enter_raw() < 0) {
    operation = "terminal";
    error = errno;
  }

  if (sigprocmask(SIG_SETMASK, &previous, NULL) < 0 && !error) {
    operation = "signals";
    error = errno;
  }
  if (!error && event_loop_run(serial_fd, interactive ? config.quit_key : -1) < 0) {
    operation = "ultracoman";
    error = errno;
  }

  if (terminal_restore() < 0 && !error) {
    operation = "restore terminal";
    error = errno;
  }
  if (serial_fd >= 0 && serial_close(serial_fd, &saved_serial) < 0 && !error) {
    operation = config.serial.device;
    error = errno;
  }
  serial_fd = -1;
  if (error) {
    fprintf(stderr, "%s: %s\n", operation, strerror(error));
    return 1;
  }
  return 0;
}
