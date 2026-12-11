import ctypes as C
import sys
from pathlib import Path
lib=C.CDLL(str(Path(sys.argv[1]).resolve()))
lib.mlc_create.argtypes=[C.c_char_p,C.c_void_p,C.c_int]
lib.mlc_create.restype=C.c_void_p
lib.mlc_destroy.argtypes=[C.c_void_p]
lib.mlc_destroy.restype=None
MODELS=['RS16', 'RS32', 'RSBP', 'RSHELIOS', 'RSHELIOS_16P', 'RS80', 'RS128', 'RSM1', 'RSM2', 'RSEMX', 'RSFAIRY', 'RSEM4', 'RSAIRY', 'RS48', 'RSP48', 'RSP80', 'RSP128', 'RSM3', 'RSE1', 'RSM1_JUMBO', 'RSMX']
for model in MODELS:
    error=C.create_string_buffer(1024)
    handle=lib.mlc_create(model.encode(),error,len(error))
    if not handle: raise RuntimeError(f'{model}: {error.value!r}')
    lib.mlc_destroy(handle)
    print(model,'OK',flush=True)
error=C.create_string_buffer(1024)
assert not lib.mlc_create(b'INVALID_MODEL',error,len(error))
print('All',len(MODELS),'model initialization tests passed')
