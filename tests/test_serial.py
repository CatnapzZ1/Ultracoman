"""Exercise the CLI with a pseudo-terminal at each end of a serial session."""

import os
import select
import signal
import subprocess
import sys
import termios
import time
import unittest


BINARY = "build/ultracoman"
TIMEOUT = 3


class SerialTests(unittest.TestCase):
    def pty_pair(self):
        master_fd, slave = os.openpty()
        master = os.fdopen(master_fd, "r+b", buffering=0)
        self.addCleanup(master.close)
        self.addCleanup(os.close, slave)
        return master, slave

    def setUp(self):
        self.peer, self.serial = self.pty_pair()
        self.keyboard, self.terminal = self.pty_pair()
        self.device = os.ttyname(self.serial)
        attrs = termios.tcgetattr(self.serial)
        attrs[0] |= termios.IXOFF | termios.IXANY
        attrs[2] |= termios.CSTOPB
        termios.tcsetattr(self.serial, termios.TCSANOW, attrs)
        self.saved_serial = termios.tcgetattr(self.serial)
        self.saved_terminal = termios.tcgetattr(self.terminal)

    def start(self, piped=False):
        proc = subprocess.Popen(
            [BINARY, self.device, "19200"],
            stdin=subprocess.PIPE if piped else self.terminal,
            stdout=subprocess.PIPE, stderr=subprocess.PIPE,
        )
        self.addCleanup(proc.stdout.close)
        self.addCleanup(proc.stderr.close)
        if piped:
            self.addCleanup(proc.stdin.close)
        self.addCleanup(proc.wait, TIMEOUT)
        self.addCleanup(proc.kill)

        # Wait until startup has configured the endpoint we will write to.
        fd = self.serial if piped else self.terminal
        deadline = time.monotonic() + TIMEOUT
        while termios.tcgetattr(fd)[3] & termios.ICANON:
            if proc.poll() is not None:
                self.fail(f"startup failed: {proc.stderr.read()!r}")
            if time.monotonic() >= deadline:
                self.fail("timed out waiting for raw mode")
            time.sleep(0.005)
        return proc

    def expect_bytes(self, stream, expected):
        data = bytearray()
        deadline = time.monotonic() + TIMEOUT
        while len(data) < len(expected):
            remaining = max(0, deadline - time.monotonic())
            if not select.select([stream], [], [], remaining)[0]:
                self.fail(f"read timed out after {bytes(data)!r}")
            chunk = os.read(stream.fileno(), len(expected) - len(data))
            if not chunk:
                break
            data.extend(chunk)
        self.assertEqual(data, expected)

    def test_cli(self):
        for flag in ("-h", "--help"):
            result = subprocess.run([BINARY, flag], capture_output=True, timeout=TIMEOUT)
            self.assertEqual(result.returncode, 0)
            self.assertIn(b"DEVICE", result.stdout)
            self.assertFalse(result.stderr)
        for args in ([], [self.device, "12x"], [self.device, "12345"],
                     ["/dev/null/missing", "9600"]):
            with self.subTest(args=args):
                result = subprocess.run([BINARY, *args], capture_output=True, timeout=TIMEOUT)
                self.assertNotEqual(result.returncode, 0)
                self.assertFalse(result.stdout)
                self.assertTrue(result.stderr)

    def test_interactive_transfer_and_quit(self):
        proc = self.start()
        attrs = termios.tcgetattr(self.serial)
        self.assertEqual(attrs[4:6], [termios.B19200, termios.B19200])
        self.assertEqual(attrs[2] & (termios.CSIZE | termios.PARENB | termios.CSTOPB),
                         termios.CS8)
        self.assertEqual(attrs[0] & (termios.IXON | termios.IXOFF | termios.IXANY), 0)
        incoming = b"\x00\x03\x11\x13\x1d\r\n\xff"
        self.peer.write(incoming)
        self.expect_bytes(proc.stdout, incoming)
        outgoing = b"\x00\x03\x11\x13\r\n\xff"
        self.keyboard.write(outgoing)
        self.expect_bytes(self.peer, outgoing)
        self.keyboard.write(b"last\x1ddiscard")
        self.assertEqual(proc.wait(TIMEOUT), 0)
        self.expect_bytes(self.peer, b"last")
        self.assertFalse(select.select([self.peer], [], [], 0)[0])
        self.assertEqual(termios.tcgetattr(self.terminal), self.saved_terminal)
        self.assertEqual(termios.tcgetattr(self.serial), self.saved_serial)

    def test_pipeline_bytes_and_eof(self):
        proc = self.start(piped=True)
        payload = bytes(range(256))
        stdout, stderr = proc.communicate(payload, timeout=TIMEOUT)
        self.assertEqual(proc.returncode, 0, stderr)
        self.assertEqual(stdout, b"")
        self.expect_bytes(self.peer, payload)
        self.assertEqual(termios.tcgetattr(self.serial), self.saved_serial)

    def test_signal_restores_ttys(self):
        proc = self.start()
        proc.send_signal(signal.SIGTERM)
        self.assertNotEqual(proc.wait(TIMEOUT), 0)
        self.assertEqual(termios.tcgetattr(self.terminal), self.saved_terminal)
        self.assertEqual(termios.tcgetattr(self.serial), self.saved_serial)

    def test_closed_stdout_restores_ttys(self):
        proc = self.start()
        proc.stdout.close()
        self.peer.write(b"x")
        self.assertNotEqual(proc.wait(TIMEOUT), 0)
        self.assertEqual(termios.tcgetattr(self.terminal), self.saved_terminal)
        self.assertEqual(termios.tcgetattr(self.serial), self.saved_serial)

    def test_serial_disconnect(self):
        proc = self.start()
        self.peer.close()
        proc.wait(TIMEOUT)
        self.assertEqual(termios.tcgetattr(self.terminal), self.saved_terminal)


if __name__ == "__main__":
    if len(sys.argv) > 1 and not sys.argv[1].startswith("-"):
        BINARY = sys.argv.pop(1)
    unittest.main(verbosity=2)
