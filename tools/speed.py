"""The game's own clock against real time, from a test copy that tools/capture.ps1 is running.
usage: speed.py <slot> <from s> <to s>   seconds after this script starts; run it beside SLOT=n tools/test.sh

Reads the guest's frame count (0x32B630), summed game time (0x32B634) and frame step (0x317144). speed 1.00 is right.
"""
import ctypes as C, ctypes.wintypes as W, os, struct, sys, time
K = C.WinDLL('kernel32', use_last_error=True)
P = C.WinDLL('psapi')
K.OpenProcess.restype = W.HANDLE
K.OpenProcess.argtypes = [W.DWORD, W.BOOL, W.DWORD]
K.ReadProcessMemory.argtypes = [W.HANDLE, C.c_void_p, C.c_void_p, C.c_size_t, C.c_void_p]
K.QueryFullProcessImageNameW.argtypes = [W.HANDLE, W.DWORD, W.LPWSTR, C.POINTER(W.DWORD)]
K.CloseHandle.argtypes = [W.HANDLE]
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BASE = 0x100000000
slot, start, end = sys.argv[1], float(sys.argv[2]), float(sys.argv[3])
exe = os.path.normcase(os.path.join(ROOT, 'out', 'sweep', slot, 'Ratatouille.exe'))
t0 = time.perf_counter()

def find():
    ids = (W.DWORD * 4096)(); n = W.DWORD()
    P.EnumProcesses(ids, C.sizeof(ids), C.byref(n))
    for pid in ids[:n.value // 4]:
        h = K.OpenProcess(0x1010, False, pid)  # read memory, query limited
        if not h: continue
        name = C.create_unicode_buffer(1024); size = W.DWORD(1024)
        if K.QueryFullProcessImageNameW(h, 0, name, C.byref(size)) and os.path.normcase(name.value) == exe: return h
        K.CloseHandle(h)

def read(h, va, fmt):
    b = C.create_string_buffer(4)
    if not K.ReadProcessMemory(h, BASE + va, b, 4, None): raise SystemExit('the game is gone')
    return struct.unpack(fmt, b.raw)[0]

time.sleep(start)
h = find()
if not h: raise SystemExit('not running')
a = time.perf_counter(); f0 = read(h, 0x32B630, '<I'); g0 = read(h, 0x32B634, '<f'); steps = []
while time.perf_counter() - t0 < end:
    steps.append(read(h, 0x317144, '<f')); time.sleep(0.005)
b = time.perf_counter(); f1 = read(h, 0x32B630, '<I'); g1 = read(h, 0x32B634, '<f')
print(f'slot {slot}: {(f1 - f0) / (b - a):.1f} fps, speed {(g1 - g0) / (b - a):.3f}, '
      f'step {min(steps) * 1000:.2f} to {max(steps) * 1000:.2f} ms')
