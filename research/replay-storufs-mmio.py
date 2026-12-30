#!/usr/bin/env python3
"""Execute both exact inbox StorUFS ARM64 MMIO-selection routines under QEMU.

No phone access, no driver installation and no modified Windows binary. The
COFF image stays in a temporary ARM64 user process; its one called Storport
import is a controlled stub. Tests address-selection logic only, not real
MMIO, Windows resource assignment, DMA, IRQ, link startup or full driver init.
Offsets are pinned to the SHA256 below and checked against inspected machine
code/public symbols. Microsoft code is read from the supplied local binary;
it is not embedded in this script or copied into the repository.
"""
from pathlib import Path
import hashlib
import struct
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
variants = [
    ('WinPE 19041.1', 'winpe-reference',
     '93b7c0df46f569bf76d9c7ee57e59e20f508a82227f7b4d34433fbf674c977b1', 0x8d48, 0xf150),
    ('Installed Windows 19041.3636', 'windows-native',
     '575b0e8d93a7787871418830693d59e1c997de840ac00f208722ea22bfbc0472', 0xa468, 0x12190),
]


def load_image(folder, expected, function):
    data = (root / 'logs/research-audit-2026-10-29' / folder / 'storufs.sys').read_bytes()
    assert hashlib.sha256(data).hexdigest() == expected
    pe = struct.unpack_from('<I', data, 0x3c)[0]
    assert data[pe:pe+4] == b'PE\0\0'
    assert struct.unpack_from('<H', data, pe+4)[0] == 0xaa64
    optional = pe+24
    assert struct.unpack_from('<Q', data, optional+24)[0] == 0x1c0000000
    size = struct.unpack_from('<I', data, optional+56)[0]
    section_count = struct.unpack_from('<H', data, pe+6)[0]
    section_start = optional+struct.unpack_from('<H', data, pe+20)[0]
    image = bytearray(size)
    for i in range(section_count):
        offset = section_start+40*i
        rva, raw_size, raw_offset = struct.unpack_from('<III', data, offset+12)
        assert rva+raw_size <= size and raw_offset+raw_size <= len(data)
        image[rva:rva+raw_size] = data[raw_offset:raw_offset+raw_size]
    assert image[function:function+4] == bytes.fromhex('f353bea9')
    assert b'FeatureFlags\0' in image
    return image

program = r'''
#define _GNU_SOURCE
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
static uint32_t calls, seen_bus, seen_length, seen_io;
static uint64_t seen_address;
static int reject_mapping;
static void *map_stub(void *extension, uint32_t bus, uint32_t number,
                      uint64_t address, uint32_t length, uint8_t io) {
    assert(extension && number==0);
    calls++; seen_bus=bus; seen_address=address; seen_length=length; seen_io=io;
    return reject_mapping ? NULL : (void *)(uintptr_t)0x12345000;
}
static void put32(void *buffer, size_t offset, uint32_t value) { memcpy((char *)buffer+offset,&value,4); }
static void put64(void *buffer, size_t offset, uint64_t value) { memcpy((char *)buffer+offset,&value,8); }
static uint64_t get64(void *buffer, size_t offset) { uint64_t value; memcpy(&value,(char *)buffer+offset,8); return value; }
#ifdef TEST_FIND_ADAPTER
static uint32_t registry_calls;
static uint32_t extended_stub(uint32_t operation, void *extension, void *address,
                              const char *name, uint32_t type, void **buffer, uint32_t *length) {
    assert(operation==62 && extension && !address && name && type==4 && buffer && *buffer && *length==4);
    registry_calls++;
    return 1; // Non-success registry lookup: retain real driver defaults.
}
#endif
int main(int argc, char **argv) {
    assert(argc==2);
    void *image=mmap((void *)(uintptr_t)0x1c0000000,IMAGE_SIZE,
                    PROT_READ|PROT_WRITE|PROT_EXEC,MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED_NOREPLACE,-1,0);
    assert(image!=(void *)-1 && image==(void *)(uintptr_t)0x1c0000000);
    FILE *file=fopen(argv[1],"rb"); assert(file);
    assert(fread(image,1,IMAGE_SIZE,file)==IMAGE_SIZE); fclose(file);
    put64(image,MAP_IAT_RVA,(uintptr_t)map_stub);
    __builtin___clear_cache(image,(char *)image+IMAGE_SIZE);
    void (*select_mmio)(void *,void *)=(void (*)(void *,void *))((char *)image+MAP_FUNCTION_RVA);
    _Alignas(16) uint8_t extension[0x2600]={0}, configuration[0x300]={0}, ranges[16]={0};
    put32(configuration,8,17); // ACPIBus
    put32(configuration,0x34,1);
    put64(configuration,0x38,(uintptr_t)ranges);
    put64(ranges,0,0x04804000); put32(ranges,8,0x3000); ranges[12]=1;
    select_mmio(extension,configuration);
    assert(calls==0 && get64(extension,0)==0);
    puts("ACPI, flags=0: no mapping attempted; register pointer stays NULL");
    put32(extension,0xdc4,0x40000000);
    select_mmio(extension,configuration);
    assert(calls==1 && get64(extension,0)==0x12345000);
    assert(seen_bus==15 && seen_address==0x04804000 && seen_length==0x3000 && seen_io==0);
    puts("ACPI, flag bit30: maps first supplied MMIO range using PNPISABus");
    memset(extension,0,sizeof(extension)); calls=0;
    put32(configuration,8,5); put64(extension,0xda0,0x04804000); // PCI path already knows BAR
    select_mmio(extension,configuration);
    assert(calls==1 && get64(extension,0)==0x12345000 && seen_bus==5);
    puts("PCI control, known BAR: mapping succeeds without bit30");
    memset(extension,0,sizeof(extension)); calls=0;
    put64(extension,0xda0,0x04805000);
    select_mmio(extension,configuration);
    assert(calls==0 && get64(extension,0)==0);
    puts("PCI negative control, mismatched BAR: no mapping attempted");
    put32(configuration,0x34,0); calls=0;
    select_mmio(extension,configuration);
    assert(calls==0 && get64(extension,0)==0);
    puts("No supplied ranges, flags=0: no mapping attempted");
    memset(extension,0,sizeof(extension)); calls=0; reject_mapping=1;
    put32(configuration,0x34,1);
    put32(configuration,8,17); put32(extension,0xdc4,0x40000000);
    select_mmio(extension,configuration);
    assert(calls==1 && get64(extension,0)==0);
    puts("ACPI failure control: rejected map remains NULL");
#ifdef TEST_FIND_ADAPTER
    memset(extension,0,sizeof(extension)); calls=0; reject_mapping=0;
    put64(image,0xf128,(uintptr_t)extended_stub);
    uint8_t again=0;
    uint32_t (*find_adapter)(void *,void *,void *,void *,void *,void *)=
      (uint32_t (*)(void *,void *,void *,void *,void *,void *))((char *)image+0x18b0);
    uint32_t result=find_adapter(extension,NULL,NULL,NULL,configuration,&again);
    assert(result==3 && calls==0 && registry_calls && get64(extension,0)==0);
    puts("Full unmodified UfsFindAdapter, modeled ACPI/default registry: SP_RETURN_BAD_CONFIG=3");
#endif
    assert(munmap(image,IMAGE_SIZE)==0);
    puts("PASS: actual ARM64 StorUFS MMIO-selector execution; physical compatibility untested");
    return 0;
}
'''

for label, source_folder, sha256, function_rva, iat_rva in variants:
    image = load_image(source_folder, sha256, function_rva)
    print(label + ' SHA256=' + sha256, flush=True)
    with tempfile.TemporaryDirectory(prefix='storufs-replay-') as directory:
        folder = Path(directory)
        (folder/'image.bin').write_bytes(image)
        (folder/'replay.c').write_text(program.replace('IMAGE_SIZE', str(len(image)))
                                     .replace('MAP_IAT_RVA', hex(iat_rva))
                                     .replace('MAP_FUNCTION_RVA', hex(function_rva)))
        subprocess.run(['aarch64-linux-gnu-gcc', '-static', '-std=c11', '-O2',
                        *(['-DTEST_FIND_ADAPTER'] if source_folder == 'winpe-reference' else []),
                        '-Wall', '-Wextra', '-Werror', str(folder/'replay.c'),
                        '-o', str(folder/'replay')], check=True)
        subprocess.run(['qemu-aarch64', str(folder/'replay'), str(folder/'image.bin')],
                       check=True, timeout=30)
