"""Linux PTY end-to-end tests; no physical hardware or third-party modules."""
import errno
import os
import pathlib
import pty
import select
import signal
import subprocess
import termios
import time

binary=pathlib.Path(__file__).resolve().parents[1]/'bin/ttm_linux'

def session(use_stdio,terminate=False):
    master,slave=pty.openpty()
    before=termios.tcgetattr(slave)
    args=[str(binary),'--board','--headless']
    args+=['--stdio'] if use_stdio else ['--serial',os.ttyname(slave)]
    proc=subprocess.Popen(args,stdin=slave if use_stdio else subprocess.DEVNULL,
                          stdout=slave if use_stdio else subprocess.DEVNULL,stderr=subprocess.PIPE)
    data=bytearray()
    def expect(token,timeout=3):
        deadline=time.monotonic()+timeout
        while token not in data and time.monotonic()<deadline:
            if select.select([master],[],[],0.1)[0]:
                try: data.extend(os.read(master,8192))
                except OSError as e:
                    if e.errno!=errno.EIO: raise
        assert token in data,(token,bytes(data),proc.poll())
    try:
        expect(b'@EVT READY TTM_SERIAL_V1\n')
        os.write(master,b'@CMD 1 PI');time.sleep(0.03)
        assert b'@RSP 1 ' not in data
        os.write(master,b'NG\n@CMD 2 STATUS GET\r\n')
        expect(b'@RSP 1 OK PONG\n');expect(b'@RSP 2 OK LED NA BEEP NA\n')
        os.write(master,b'X'*5000+b'@CMD bad LED SET 1\n@CMD 3 PING\n')
        expect(b'@RSP 3 OK PONG\n');assert b'@RSP bad' not in data
        if terminate:
            proc.send_signal(signal.SIGTERM)
        else:
            os.write(master,b'@CMD 4 SESSION CLOSE\n');expect(b'@RSP 4 OK BYE\n')
        assert proc.wait(timeout=3)==0
        after=termios.tcgetattr(slave)
        assert after==before,'terminal settings were not restored'
        print('PASS', 'console' if use_stdio else 'serial-device', 'SIGTERM' if terminate else 'protocol-close')
    finally:
        if proc.poll() is None:proc.kill();proc.wait()
        os.close(master);os.close(slave)

session(True)
session(False)
session(True,terminate=True)
