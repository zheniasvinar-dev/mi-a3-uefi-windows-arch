#!/usr/bin/env python3
"""Replay the exact WinPE Storport FindAdapter return-to-NTSTATUS conversion.

Only a Linux user process is used. The real ARM64 routine receives synthetic
framework structures and a controlled miniport callback; its CFG trampoline
is replaced by an equivalent branch to that callback. No Windows/phone I/O.
This proves the conversion for these inputs, not which branch the phone took.
"""
from pathlib import Path
import hashlib
import struct
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
data = (root / 'logs/v40-storufs-analysis/storport.sys').read_bytes()
assert hashlib.sha256(data).hexdigest() == '57cd4071829cdc625e52580c47d43bb0ae770702800f7974f651d2843fa2b5f4'
pe = struct.unpack_from('<I', data, 0x3c)[0]
assert data[pe:pe+4] == b'PE\0\0' and struct.unpack_from('<H', data, pe+4)[0] == 0xaa64
optional = pe+24
assert struct.unpack_from('<Q', data, optional+24)[0] == 0x1c0000000
image = bytearray(struct.unpack_from('<I', data, optional+56)[0])
section_start = optional+struct.unpack_from('<H', data, pe+20)[0]
for i in range(struct.unpack_from('<H', data, pe+6)[0]):
    offset = section_start+40*i
    rva, size, raw = struct.unpack_from('<III', data, offset+12)
    assert rva+size <= len(image) and raw+size <= len(data)
    image[rva:rva+size] = data[raw:raw+size]
assert image[0x14910:0x14914] == bytes.fromhex('f353bca9')
assert struct.unpack_from('<I', image, 0x28b58)[0] == 0xc0000182

program = r'''
#define _GNU_SOURCE
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
static uint32_t miniport_reply, calls;
static uint32_t miniport(void *extension,void *context,void *bus,void *args,void *config,void *again) {
    assert(extension && !context && !bus && args && config && again);
    calls++; return miniport_reply;
}
extern void dispatch(void);
__asm__(".global dispatch\ndispatch:\n br x9\n");
static void put32(void *p,size_t o,uint32_t n) { memcpy((char *)p+o,&n,4); }
static void put64(void *p,size_t o,uint64_t n) { memcpy((char *)p+o,&n,8); }
int main(int argc,char **argv) {
    assert(argc==2);
    void *image=mmap((void *)(uintptr_t)0x1c0000000,IMAGE_SIZE,
      PROT_READ|PROT_WRITE|PROT_EXEC,MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED_NOREPLACE,-1,0);
    assert(image!=(void *)-1 && image==(void *)(uintptr_t)0x1c0000000);
    FILE *file=fopen(argv[1],"rb"); assert(file);
    assert(fread(image,1,IMAGE_SIZE,file)==IMAGE_SIZE); fclose(file);
    put64(image,0x6c8a8,(uintptr_t)dispatch);
    put32(image,0x67840,0); // No debug tracing paths in the synthetic framework.
    __builtin___clear_cache(image,(char *)image+IMAGE_SIZE);
    uint32_t (*find)(void *,void *)=(uint32_t (*)(void *,void *))((char *)image+0x14910);
    _Alignas(16) uint8_t framework[0x200], adapter[0x1600], init[0xd0], extension[0x2600];
    const uint32_t expected[]={0xc0000225,0,0xc00000c2,0xc0000182,0xc00000e5};
    for (miniport_reply=0;miniport_reply<5;miniport_reply++) {
        memset(framework,0,sizeof(framework)); memset(adapter,0,sizeof(adapter));
        memset(init,0,sizeof(init)); memset(extension,0,sizeof(extension)); calls=0;
        put64(framework,0,(uintptr_t)adapter);
        put64(framework,0xe8,(uintptr_t)init);
        put64(framework,0xf0,(uintptr_t)extension);
        put32(init,0,0xd0); put64(init,0x20,(uintptr_t)miniport);
        framework[0x59]=framework[0x5a]=framework[0x62]=framework[0x63]=1;
        put32(framework,0xd4,32); put32(framework,0xd8,32); put32(framework,0xdc,32);
        uint32_t result=find(framework,"controlled input");
        assert(calls==1 && result==expected[miniport_reply]);
        printf("FindAdapter return %u -> NTSTATUS 0x%08X\n",miniport_reply,result);
    }
    assert(munmap(image,IMAGE_SIZE)==0);
    puts("PASS: real Storport converts SP_RETURN_BAD_CONFIG=3 to STATUS_DEVICE_CONFIGURATION_ERROR");
    return 0;
}
'''.replace('IMAGE_SIZE', str(len(image)))
with tempfile.TemporaryDirectory(prefix='storport-status-') as directory:
    folder = Path(directory)
    (folder/'image.bin').write_bytes(image)
    (folder/'replay.c').write_text(program)
    subprocess.run(['aarch64-linux-gnu-gcc', '-static', '-std=c11', '-O2',
                    '-Wall', '-Wextra', '-Werror', str(folder/'replay.c'),
                    '-o', str(folder/'replay')], check=True)
    subprocess.run(['qemu-aarch64', str(folder/'replay'), str(folder/'image.bin')],
                   check=True, timeout=30)
