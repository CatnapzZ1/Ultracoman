#include "ultracoman/cli.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static speed_t parse_baud(const char *text) {
  char *end;
  long value = strtol(text, &end, 10);
  if (end == text || *end != '\0') {
    return B0;
  }
  switch (value) {
  case 9600:
    return B9600;
  case 19200:
    return B19200;
  case 38400:
    return B38400;
  case 57600:
    return B57600;
  case 115200:
    return B115200;
  default:
    return B0;
  }
}

void cli_print_usage(FILE *stream, const char *program) {
  fprintf(stream,
          "Usage:\n"
          " %s DEVICE BAUD\n"
          "\n"
          "Example:\n"
          " %s /dev/ttyUSB0 115200\n"
          "\n"
          "Baud rates: 9600, 19200, 38400, 57600, 115200\n"
          "Quit with Ctrl+] on a terminal, or EOF on redirected input.\n",
          program, program);
}

CliResult cli_parse(int argc, char **argv, AppConfig *config) {
  if (argc == 2 &&
      (strcmp(argv[1], "-h") == 0 || strcmp(argv[1], "--help") == 0)) {
    return CLI_HELP;
  }

  if (argc != 3) {
    return CLI_ERROR;
  }

  config->serial.device = argv[1];
  config->serial.speed = parse_baud(argv[2]);
  if (config->serial.speed == B0) {
    return CLI_ERROR;
  }
  config->quit_key = 0x1d;
  return CLI_OK;
}
