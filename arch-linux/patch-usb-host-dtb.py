#!/usr/bin/env python3
"""Wire PMI632 usb-vbus-regulator@1100 as vdd-vbus-supply on typec@1500 in Mi A3 Android boot.img.

Mainline SM6125 DTB includes usb-vbus-regulator@1100 (qcom,pmi632-vbus-reg) and
typec@1500 (qcom,pmi632-typec), but omits vdd-vbus-supply on typec@1500, causing
`supply vdd-vbus not found, using dummy regulator` and `vbus vsafe5v fail`.
This script unpacks an Android boot.img with appended DTB, wires vdd-vbus-supply,
and repacks it with an updated SHA-1 boot header digest.
"""
import argparse, hashlib, re, struct, subprocess, tempfile
from pathlib import Path


def pad(buf: bytes, page: int = 4096) -> bytes:
    rem = len(buf) % page
    return buf if rem == 0 else buf + b"\x00" * (page - rem)


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("input_img", type=Path)
    ap.add_argument("output_img", type=Path)
    args = ap.parse_args()

    orig = args.input_img.read_bytes()
    magic, ksize, kaddr, rsize, raddr, ssize, saddr, taddr, psize, hdrver = struct.unpack("<8s9I", orig[:44])
    assert magic == b"ANDROID!" and psize == 4096, f"Unsupported boot image: {magic!r} psize={psize}"

    koff = psize
    kernel = orig[koff:koff + ksize]
    roff = koff + len(pad(kernel, psize))
    ramdisk = orig[roff:roff + rsize]

    dtb_idx = kernel.rfind(b"\xd0\x0d\xfe\xed")
    assert dtb_idx > 0, "Appended DTB magic 0xd00dfeed not found in kernel"
    kernel_gz, dtb = kernel[:dtb_idx], kernel[dtb_idx:]

    with tempfile.TemporaryDirectory() as tmp:
        t = Path(tmp)
        (t / "orig.dtb").write_bytes(dtb)
        subprocess.check_call(["dtc", "-I", "dtb", "-O", "dts", "-o", str(t / "orig.dts"), str(t / "orig.dtb")])
        dts = (t / "orig.dts").read_text()

        phandles = [int(x, 16) for x in re.findall(r"phandle\s*=\s*<0x([0-9a-fA-F]+)>", dts)]
        vbus_ph = max(phandles) + 1

        m_vbus = re.search(r"(usb-vbus-regulator@1100\s*\{[^}]*?)(\n\t+\};)", dts)
        assert m_vbus, "usb-vbus-regulator@1100 node not found"
        dts = dts[:m_vbus.start()] + m_vbus.group(1) + f"\n\t\t\t\t\tphandle = <0x{vbus_ph:x}>;" + m_vbus.group(2) + dts[m_vbus.end():]

        m_typec = re.search(r'(typec@1500\s*\{\s*\n\s*compatible = "qcom,pmi632-typec";)', dts)
        assert m_typec, "typec@1500 node not found"
        dts = dts[:m_typec.end()] + f"\n\t\t\t\t\tvdd-vbus-supply = <0x{vbus_ph:x}>;" + dts[m_typec.end():]

        (t / "patched.dts").write_text(dts)
        subprocess.check_call(["dtc", "-I", "dts", "-O", "dtb", "-o", str(t / "patched.dtb"), str(t / "patched.dts")])
        new_kernel = kernel_gz + (t / "patched.dtb").read_bytes()

    hdr = bytearray(orig[:psize])
    struct.pack_into("<I", hdr, 8, len(new_kernel))
    h = hashlib.sha1()
    h.update(new_kernel); h.update(struct.pack("<I", len(new_kernel)))
    h.update(ramdisk); h.update(struct.pack("<I", len(ramdisk)))
    h.update(b""); h.update(struct.pack("<I", 0))
    hdr[576:596] = h.digest()

    out = bytes(hdr) + pad(new_kernel, psize) + pad(ramdisk, psize)
    args.output_img.write_bytes(out)
    print(f"Wrote {args.output_img} ({len(out)} bytes, sha256={hashlib.sha256(out).hexdigest()})")


if __name__ == "__main__":
    main()
