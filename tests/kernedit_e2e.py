#!/usr/bin/env python3
"""End-to-end tests for KernEdit: start the real program in QEMU (RISC-V "virt" machine), type keys into its serial
port, read what it sends back through a small terminal emulator, and check the screen.
Usage: python3 -I tests/kernedit_e2e.py [path/to/kernedit.elf]"""
import os, re, subprocess, sys, threading, time, queue

ELF = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "build", "kernedit", "kernedit.elf")
W, H = 80, 25

class Screen:
    """Minimal VT100 terminal: understands the escape codes KernEdit uses (cursor move, clear, colours)."""
    def __init__(self):
        self.ch = [[' '] * W for _ in range(H)]
        self.rev = [[False] * W for _ in range(H)]
        self.x = self.y = 0
        self.reverse = False
        self.state = 0; self.buf = ""
        self.unknown = set()
    def feed(self, data):
        for c in data.decode("latin-1"):
            if self.state == 0:
                if c == "\x1b": self.state = 1
                elif c == "\r": self.x = 0
                elif c == "\n": self.y = min(self.y + 1, H - 1)
                elif c >= " ": self.put(c)
            elif self.state == 1:
                if c == "[": self.state = 2; self.buf = ""
                else: self.state = 0
            else:
                if c.isdigit() or c == ";": self.buf += c; continue
                self.state = 0
                p = [int(v) if v else 0 for v in self.buf.split(";")] if self.buf else []
                if c in "Hf": self.y = min(max((p[0] if p else 1) - 1, 0), H - 1); self.x = min(max((p[1] if len(p) > 1 else 1) - 1, 0), W - 1)
                elif c == "J": self.ch = [[' '] * W for _ in range(H)]; self.rev = [[False] * W for _ in range(H)]
                elif c == "m": self.reverse = (7 in p) or (46 in p)
                else: self.unknown.add(c)
    def put(self, c):
        if self.x >= W: self.x = 0; self.y = min(self.y + 1, H - 1)
        self.ch[self.y][self.x] = c; self.rev[self.y][self.x] = self.reverse; self.x += 1
    def row(self, y): return "".join(self.ch[y])

class Session:
    def __init__(self):
        self.p = subprocess.Popen(["qemu-system-riscv32", "-machine", "virt", "-display", "none", "-serial", "stdio", "-monitor", "none",
                                   "-bios", "none", "-kernel", ELF], stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL)
        self.q = queue.Queue(); self.screen = Screen(); self.raw = b""
        threading.Thread(target=self._reader, daemon=True).start()
        self.settle()
    def _reader(self):
        while True:
            d = os.read(self.p.stdout.fileno(), 4096)
            if not d: self.q.put(None); return
            self.q.put(d)
    def settle(self, quiet=0.25, limit=15.0):
        """Read output until nothing new arrives for `quiet` seconds."""
        end = time.time() + limit
        while time.time() < end:
            try: d = self.q.get(timeout=quiet)
            except queue.Empty: return
            if d is None: return
            self.raw += d; self.screen.feed(d)
    def send(self, data, quiet=0.25):
        if isinstance(data, str): data = data.encode("latin-1")
        try: self.p.stdin.write(data); self.p.stdin.flush()
        except BrokenPipeError: pass
        self.settle(quiet)
    def wait_exit(self, timeout=5):
        try: self.p.wait(timeout=timeout)
        except subprocess.TimeoutExpired: pass
        self.settle(0.2)
        return self.p.poll() is not None
    def close(self):
        if self.p.poll() is None: self.p.kill()
        self.p.wait()

UP, DOWN, RIGHT, LEFT = "\x1b[A", "\x1b[B", "\x1b[C", "\x1b[D"
HOME, END, DEL, PGUP, PGDN = "\x1b[H", "\x1b[F", "\x1b[3~", "\x1b[5~", "\x1b[6~"
CTRL_S, CTRL_O, CTRL_Q, ENTER, BS, ESC = "\x13", "\x0f", "\x11", "\r", "\x7f", "\x1b"

results = []
def check(name, cond, detail=""):
    results.append((name, bool(cond)))
    print(("  ok   " if cond else "  FAIL ") + name + ("" if cond else "   <-- " + detail))

def status(s): return s.row(24)
def pos(s):
    m = re.search(r"Ln (\d+) Col (\d+)\s+(\d+)L", status(s))
    return tuple(int(v) for v in m.groups()) if m else None
def dump(s): return "\n".join(s.row(y).rstrip() for y in range(H))

def test_startup():
    t = Session(); s = t.screen
    check("startup: help row shows keys", "^S Save  ^O Open  ^Q Quit" in s.row(23), s.row(23))
    check("startup: status bar", pos(s) == (1, 1, 1) and "[no name]" in status(s), status(s))
    check("startup: line number 1 and tildes", s.row(0).startswith("   1 ") and s.row(1).startswith("     ~") and s.row(22).startswith("     ~"), s.row(0) + "|" + s.row(1))
    check("startup: status bar is reverse video, cursor at text start", all(s.rev[24]) and (s.x, s.y) == (5, 0), f"cursor {(s.x, s.y)}")
    check("startup: no unknown escape codes", not s.unknown, str(s.unknown))
    t.close()

def test_typing_and_moving():
    t = Session(); s = t.screen
    t.send("Hello, RISC-V!")
    check("typing: text on row 0", s.row(0)[5:19] == "Hello, RISC-V!", s.row(0))
    check("typing: status shows Col 15 and [+]", pos(s) == (1, 15, 1) and "[+]" in status(s), status(s))
    t.send(ENTER + "second line" + ENTER + "third")
    check("enter: three lines", pos(s) == (3, 6, 3) and s.row(2)[5:10] == "third", status(s))
    t.send(UP); check("up keeps column", pos(s) == (2, 6, 3), status(s))
    t.send(UP); t.send(HOME); check("home", pos(s)[:2] == (1, 1), status(s))
    t.send(END); check("end", pos(s)[:2] == (1, 15), status(s))
    t.send(DOWN + DOWN); check("down clamps to short line ('third' is shorter than col 15)", pos(s)[:2] == (3, 6), status(s))
    t.send(LEFT + LEFT); check("left", pos(s)[:2] == (3, 4), status(s))
    t.send(RIGHT); check("right", pos(s)[:2] == (3, 5), status(s))
    t.send(BS); check("backspace removes 'r'", s.row(2)[5:9] == "thid" and pos(s)[:2] == (3, 4), s.row(2))
    t.send(DEL); check("delete removes 'd'", s.row(2)[5:9] == "thi " and pos(s)[:2] == (3, 4), s.row(2))
    t.send("\t"); check("tab inserts 4 spaces", pos(s)[1] == 8, status(s))
    t.send(HOME + UP + UP + BS); check("backspace at the very start does nothing", pos(s)[:2] == (1, 1) and s.row(0)[5:10] == "Hello", status(s))
    t.send(DOWN + HOME + BS); check("backspace at line start joins lines", pos(s)[2] == 2 and s.row(0)[5:30].startswith("Hello, RISC-V!second line"), s.row(0))
    check("no unknown escape codes", not s.unknown, str(s.unknown))
    t.close()

def test_scrolling():
    t = Session(); s = t.screen
    t.send("".join(f"line {i}\r" for i in range(1, 61)) + "end")
    check("vertical scroll: 61 lines, cursor on last", pos(s) == (61, 4, 61), status(s))
    check("vertical scroll: top visible line is 39", s.row(0).startswith("  39 line 39"), s.row(0))
    check("vertical scroll: bottom editor row is line 61", s.row(22).startswith("  61 end"), s.row(22))
    t.send(PGUP); check("page up moves 20 lines", pos(s)[0] == 41, status(s))
    t.send(PGUP + PGUP + PGUP); check("page up stops at line 1", pos(s)[0] == 1, status(s))
    check("scrolled back to the top", s.row(0).startswith("   1 line 1"), s.row(0))
    t.send(PGDN); check("page down moves 20 lines", pos(s)[0] == 21, status(s))
    # long line: horizontal scrolling
    t2 = Session(); s2 = t2.screen
    t2.send("0123456789" * 10)
    check("long line: cursor stays on screen", s2.x < 80 and pos(s2)[:2] == (1, 101), f"{(s2.x, s2.y)} {status(s2)}")
    check("long line: shows the end of the line", s2.row(0).rstrip().endswith("789"), s2.row(0))
    t2.send(HOME); check("long line: home scrolls back", s2.row(0)[5:15] == "0123456789", s2.row(0))
    t.close(); t2.close()

def test_files():
    t = Session(); s = t.screen
    t.send("saved text" + ENTER + "line two")
    t.send(CTRL_S)
    check("save: prompts for a name", "Save as:" in status(s), status(s))
    t.send("a.txt" + ENTER)
    check("save: status shows name, no [+]", "a.txt" in status(s) and "[+]" not in status(s), status(s))
    check("save: message", "Saved 19 bytes" in s.row(23), s.row(23))
    t.send(CTRL_O + "readme.txt" + ENTER)
    check("open: readme.txt shows welcome text", s.row(0)[5:25] == "Welcome to KernEdit!" and "readme.txt" in status(s), s.row(0))
    check("open: message", "Opened readme.txt" in s.row(23), s.row(23))
    t.send(CTRL_O + "a.txt" + ENTER)
    check("round trip: a.txt comes back as typed", s.row(0)[5:15] == "saved text" and s.row(1)[5:13] == "line two", s.row(0) + "|" + s.row(1))
    t.send(CTRL_O + "nothere.txt" + ENTER)
    check("open missing file: empty new file", "New file: nothere.txt" in s.row(23) and s.row(0).rstrip() == "   1", s.row(0))
    t.send("x" + CTRL_S)
    check("save with name does not prompt", "Saved 1 bytes" in s.row(23) and "Save as:" not in status(s), s.row(23))
    # cancel with Esc (a lone ESC: the editor waits briefly to see if an arrow-key sequence follows)
    t.send(CTRL_O); check("open prompt appears", "Open file:" in status(s), status(s))
    t.send(ESC, quiet=0.5); check("Esc cancels the prompt", "Open file:" not in status(s) and "nothere.txt" in status(s), status(s))
    # prompt editing
    t.send(CTRL_O + "abc" + BS + BS + "z"); check("prompt: backspace edits the name", "Open file: az" in status(s), status(s))
    t.send(ESC, quiet=0.5)
    check("no unknown escape codes", not s.unknown, str(s.unknown))
    t.close()

def test_quit():
    t = Session(); s = t.screen
    t.send("x")
    t.send(CTRL_Q)
    check("quit with unsaved text: warns and keeps running", "Unsaved changes! ^Q again to quit" in s.row(23) and t.p.poll() is None, s.row(23))
    t.send("y"); check("another key cancels the warning", "Unsaved" not in s.row(23), s.row(23))
    t.send(CTRL_Q); t.send(CTRL_Q); t.settle(0.5)
    t.wait_exit()
    check("quit twice: KernEdit exits and QEMU powers off (exit code 0)", t.p.returncode == 0 and b"KernEdit exited." in t.raw, f"rc={t.p.returncode}")
    t2 = Session(); s2 = t2.screen
    t2.send(CTRL_Q); t2.wait_exit()
    check("quit with no changes: exits at once", t2.p.returncode == 0 and b"KernEdit exited." in t2.raw, f"rc={t2.p.returncode}")
    t3 = Session(); s3 = t3.screen
    t3.send("abc" + CTRL_S + "q.txt" + ENTER + CTRL_Q); t3.wait_exit()
    check("quit after saving: exits at once", t3.p.returncode == 0, f"rc={t3.p.returncode}")
    t4 = Session(); s4 = t4.screen
    t4.send("abc"); t4.send(CTRL_O)
    check("open with unsaved text: warns", "Unsaved changes! ^O again to open" in s4.row(23) and "Open file:" not in status(s4), s4.row(23))
    t4.send(CTRL_O); check("open again: shows the prompt", "Open file:" in status(s4), status(s4))
    t.close(); t2.close(); t3.close(); t4.close()

def test_paste_and_limits():
    t = Session(); s = t.screen
    text = "".join(f"row {i:04d} " + "abcdefghij" * 3 + "\r" for i in range(300))     # about 12 KB pasted at once
    t.send(text, quiet=1.0)
    check("paste 12 KB: all 301 lines arrived", pos(s)[2] == 301, status(s))
    t.send(CTRL_S + "big.txt" + ENTER, quiet=0.5)
    check("paste: saved", "Saved 12000 bytes" in s.row(23), s.row(23))
    t.send(CTRL_O + "readme.txt" + ENTER + CTRL_O + "big.txt" + ENTER, quiet=0.5)
    check("paste: reopened file has the same size and line count", pos(s)[2] == 301 and s.row(0)[5:13] == "row 0000", status(s) + s.row(0))
    t.send(PGDN * 15, quiet=0.5)
    check("paste: page down reaches line 301", pos(s)[0] == 301, status(s))
    # windows line ends: CR LF counts as one Enter
    t2 = Session(); s2 = t2.screen
    t2.send("a\r\nb\r\nc")
    check("CR LF counts as one Enter", pos(s2)[2] == 3, status(s2))
    # a file that is full: extra characters are ignored, not a crash
    t3 = Session(); s3 = t3.screen
    chunk = ("x" * 99 + "\r") * 10
    for _ in range(34): t3.send(chunk, quiet=0.05)
    t3.settle(1.0)
    check("buffer limit: 32 KB buffer fills and the editor keeps working", t3.p.poll() is None and pos(s3) is not None, status(s3))
    t3.send(BS + "z"); check("buffer limit: still editable after it was full", "[+]" in status(s3), status(s3))
    t.close(); t2.close(); t3.close()

if __name__ == "__main__":
    if not os.path.exists(ELF): print("missing", ELF, "- build it first: make -C sw/kernedit"); sys.exit(2)
    for name, fn in list(globals().items()):
        if name.startswith("test_"):
            print(name); fn()
    bad = [n for n, ok in results if not ok]
    print(f"kernedit e2e: {len(results) - len(bad)} of {len(results)} checks passed")
    print("PASS" if not bad else "FAILED")
    sys.exit(1 if bad else 0)
