#ifndef ULTRACOMAN_EVENT_LOOP_H
#define ULTRACOMAN_EVENT_LOOP_H

/* A negative quit_key passes all input bytes through to the serial port. */
int event_loop_run(int serial_fd, int quit_key);

#endif // !ULTRACOMAN_EVENT_LOOP_H
