"""small.py: Windows' own compression for files that are only read (LZX, the same as "compact /exe:lzx"). Such a file reads as before and takes less room, under all its names.
Whoever opens it for writing makes it large again, so nothing may do that without need."""
import ctypes
import os
import struct

LEAST = 4096                                                       # smaller files take one piece of the disk anyway


def shrink(path):
    """True: the file is small now. False: it is not worth it, or this disk can't do it. Then it stays as it is"""
    import msvcrt
    if os.path.getsize(path) <= LEAST:
        return False
    k = ctypes.WinDLL('kernel32', use_last_error=True)
    k.DeviceIoControl.argtypes = [ctypes.c_void_p, ctypes.c_uint32, ctypes.c_char_p, ctypes.c_uint32, ctypes.c_void_p, ctypes.c_uint32, ctypes.c_void_p, ctypes.c_void_p]
    with open(path, 'rb') as h:                                    # version 1, file by file; version 1, LZX, no marks
        return bool(k.DeviceIoControl(msvcrt.get_osfhandle(h.fileno()), 0x9030C, struct.pack('<5I', 1, 2, 1, 1, 0), 20, None, 0, ctypes.byref(ctypes.c_uint32()), None))


def room(path):
    """how many bytes a file takes on the disk"""
    k, high = ctypes.WinDLL('kernel32', use_last_error=True), ctypes.c_uint32()
    k.GetCompressedFileSizeW.argtypes, k.GetCompressedFileSizeW.restype = [ctypes.c_wchar_p, ctypes.c_void_p], ctypes.c_uint32
    return k.GetCompressedFileSizeW(path, ctypes.byref(high)) | high.value << 32
