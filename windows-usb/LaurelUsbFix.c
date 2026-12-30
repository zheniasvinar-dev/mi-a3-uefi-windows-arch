// SPDX-License-Identifier: GPL-2.0-only
// Native ARM64 Windows 10 WDM Lower Filter Driver for Xiaomi Mi A3 (SM6125)
// Attaches below inbox USBXHCI.SYS on ACPI\QCOM0304\0:
//  1) Captures live xHCI + DWC3 + QSCRATCH + QUSB2PHY + GCC USB register snapshots
//     before/after USBXHCI.SYS starts and writes them to \SystemRoot\LaurelUsb.log.
//  2) Watches for USBCMD.HCRST completion and restores exact live-working SM6125
//     DWC3 host global registers if USBXHCI's reset cleared them (standalone
//     USBXHCI.SYS on ACPI\QCOM0304 does not invoke _DSM ce2ee385 Function 1).
#include "../windows-touch/win_wdm_arm64.h"

#define FILE_DEVICE_UNKNOWN             0x00000022U
#define DO_POWER_PAGABLE                0x00002000U
#define DO_BUFFERED_IO                  0x00000004U
#define DO_DIRECT_IO                    0x00000010U

#define OBJ_CASE_INSENSITIVE            0x00000040U
#define OBJ_KERNEL_HANDLE               0x00000200U
#define FILE_WRITE_DATA                 0x00000002U
#define FILE_APPEND_DATA                0x00000004U
#define SYNCHRONIZE                     0x00100000U
#define FILE_SHARE_READ                 0x00000001U
#define FILE_OPEN_IF                    0x00000003U
#define FILE_SYNCHRONOUS_IO_NONALERT    0x00000020U
#define FILE_ATTRIBUTE_NORMAL           0x00000080U

typedef struct _OBJECT_ATTRIBUTES {
    ULONG           Length;
    ULONG           Pad0;
    HANDLE          RootDirectory;
    PUNICODE_STRING ObjectName;
    ULONG           Attributes;
    ULONG           Pad1;
    PVOID           SecurityDescriptor;
    PVOID           SecurityQualityOfService;
} OBJECT_ATTRIBUTES;

_Static_assert(sizeof(OBJECT_ATTRIBUTES) == 0x30, "OBJECT_ATTRIBUTES size");
_Static_assert(offsetof(OBJECT_ATTRIBUTES, ObjectName) == 0x10, "ObjectName offset");
_Static_assert(offsetof(OBJECT_ATTRIBUTES, Attributes) == 0x18, "Attributes offset");

#ifndef HOST_UNIT_TEST
KERNEL_API NTSTATUS IoCreateDevice(
    PDRIVER_OBJECT DriverObject,
    ULONG DeviceExtensionSize,
    PUNICODE_STRING DeviceName,
    ULONG DeviceType,
    ULONG DeviceCharacteristics,
    BOOLEAN Exclusive,
    PDEVICE_OBJECT *DeviceObject
);
KERNEL_API VOID IoDeleteDevice(PDEVICE_OBJECT DeviceObject);
KERNEL_API PDEVICE_OBJECT IoAttachDeviceToDeviceStack(PDEVICE_OBJECT SourceDevice, PDEVICE_OBJECT TargetDevice);
KERNEL_API VOID IoDetachDevice(PDEVICE_OBJECT TargetDevice);
KERNEL_API VOID RtlInitUnicodeString(PUNICODE_STRING DestinationString, const WCHAR *SourceString);
KERNEL_API NTSTATUS ZwCreateFile(
    HANDLE *FileHandle,
    ULONG DesiredAccess,
    OBJECT_ATTRIBUTES *ObjectAttributes,
    PIO_STATUS_BLOCK IoStatusBlock,
    LARGE_INTEGER *AllocationSize,
    ULONG FileAttributes,
    ULONG ShareAccess,
    ULONG CreateDisposition,
    ULONG CreateOptions,
    PVOID EaBuffer,
    ULONG EaLength
);
KERNEL_API NTSTATUS ZwWriteFile(
    HANDLE FileHandle,
    HANDLE Event,
    PVOID ApcRoutine,
    PVOID ApcContext,
    PIO_STATUS_BLOCK IoStatusBlock,
    PVOID Buffer,
    ULONG Length,
    LARGE_INTEGER *ByteOffset,
    ULONG *Key
);
#endif

// SM6125 hardware MMIO regions (verified against live Arch Linux & UsbHost.c)
#define DWC3_PHYS_BASE          0x04E00000ULL
#define DWC3_PHYS_LEN           0x00010000U
#define QSCRATCH_PHYS_BASE      0x04EF8800ULL
#define QSCRATCH_PHYS_LEN       0x00000800U
#define QUSB_PHYS_BASE          0x01613000ULL
#define QUSB_PHYS_LEN           0x00001000U
#define GCC_USB_PHYS_BASE       0x0141A000ULL
#define GCC_USB_PHYS_LEN        0x00004000U

// xHCI offsets (CAPLENGTH read dynamically at runtime)
#define XHCI_CAPLENGTH_OFF      0x0000U
#define XHCI_HCSPARAMS1_OFF     0x0004U
#define XHCI_HCCPARAMS1_OFF     0x0010U
#define XHCI_RTSOFF_OFF         0x0018U
#define XHCI_OP_USBCMD          0x0000U
#define XHCI_OP_USBSTS          0x0004U
#define XHCI_OP_CRCR_LO         0x0018U
#define XHCI_OP_CRCR_HI         0x001CU
#define XHCI_OP_DCBAAP_LO       0x0030U
#define XHCI_OP_DCBAAP_HI       0x0034U
#define XHCI_OP_CONFIG          0x0038U
#define XHCI_OP_PORTSC1         0x0400U
#define XHCI_OP_PORTSC2         0x0410U

// DWC3 global offsets (from 0x04E00000)
#define DWC3_GSBUSCFG0          0xC100U
#define DWC3_GSBUSCFG1          0xC104U
#define DWC3_GCTL               0xC110U
#define DWC3_GSTS               0xC118U
#define DWC3_GUCTL1             0xC11CU
#define DWC3_GSNPSID            0xC120U
#define DWC3_GUCTL              0xC12CU
#define DWC3_GUCTL2             0xC19CU
#define DWC3_GUSB2PHYCFG0       0xC200U
#define DWC3_GUSB3PIPECTL0      0xC2C0U
#define DWC3_GFLADJ             0xC630U

// QSCRATCH offsets (from 0x04EF8800)
#define QSCR_GENERAL_CFG        0x0008U
#define QSCR_HS_PHY_CTRL        0x0010U
#define QSCR_CGCTL              0x0028U
#define QSCR_PWR_EVNT_IRQ_STAT  0x0058U

// QUSB2PHY offsets (from 0x01613000)
#define QUSB_PLL_STATUS         0x0038U
#define QUSB_POWER              0x00B4U

// GCC USB offsets (from 0x0141A000)
#define GCC_USB_GDSC            0x0004U
#define GCC_MASTER_CBCR         0x0010U
#define GCC_UTMI_CBCR           0x0018U
#define GCC_MASTER_CMD          0x001CU
#define GCC_MASTER_CFG          0x0020U
#define GCC_SYS_AXI             0x0080U
#define GCC_CFG_AXI             0x0084U
#define GCC_PHY_AHB             0x3008U

// Exact live-working SM6125 Linux DWC3 host register values
#define TARGET_GSBUSCFG0        0x2222000EU
#define TARGET_GSBUSCFG1        0x00001700U
#define TARGET_GUCTL1           0x850C1802U
#define TARGET_GFLADJ           0x8C80C8A0U

typedef struct _LAUREL_USB_EXT {
    PDEVICE_OBJECT      LowerDevObj;
    volatile UINT32    *Dwc3Base;
    volatile UINT32    *QscrBase;
    volatile UINT32    *QusbBase;
    volatile UINT32    *GccBase;
    KEVENT              StopEvent;
    KEVENT              ThreadExited;
    PVOID               ThreadObj;
    BOOLEAN             ThreadSpawned;
    volatile LONG       Stopping;
    ULONG               RestoreCount;
    ULONG               HcrstSeenCount;
    char                LogBuf[16384];
    ULONG               LogLen;
    ULONG               FlushedLen;
} LAUREL_USB_EXT, *PLAUREL_USB_EXT;

static void ZeroBytes(void *dst, size_t n) {
    volatile UINT8 *p = (volatile UINT8 *)dst;
    for (size_t i = 0; i < n; i++) p[i] = 0;
}

static inline void MmioBarrier(void) {
#ifndef HOST_UNIT_TEST
    __asm__ volatile("dsb sy" ::: "memory");
#else
    __sync_synchronize();
#endif
}

static UINT32 Rd32(volatile UINT32 *base, UINT32 off) {
    if (base == NULL) return 0xDEADBEEFU;
    UINT32 v = base[off >> 2];
    MmioBarrier();
    return v;
}

static void Wr32(volatile UINT32 *base, UINT32 off, UINT32 val) {
    if (base == NULL) return;
    MmioBarrier();
    base[off >> 2] = val;
    MmioBarrier();
}

static void LogChar(PLAUREL_USB_EXT ext, char c) {
    if (ext->LogLen + 1U < sizeof(ext->LogBuf)) {
        ext->LogBuf[ext->LogLen++] = c;
    }
}

static void LogStr(PLAUREL_USB_EXT ext, const char *s) {
    while (*s != '\0') LogChar(ext, *s++);
}

static void LogHex32(PLAUREL_USB_EXT ext, UINT32 v) {
    static const char hex[] = "0123456789ABCDEF";
    for (int shift = 28; shift >= 0; shift -= 4) {
        LogChar(ext, hex[(v >> shift) & 0xFU]);
    }
}

static void LogDec(PLAUREL_USB_EXT ext, ULONG v) {
    char tmp[16];
    ULONG n = 0;
    if (v == 0) { LogChar(ext, '0'); return; }
    while (v > 0 && n < sizeof(tmp)) {
        tmp[n++] = (char)('0' + (v % 10U));
        v /= 10U;
    }
    while (n > 0) LogChar(ext, tmp[--n]);
}

static void LogKvHex(PLAUREL_USB_EXT ext, const char *k, UINT32 v) {
    LogStr(ext, k);
    LogChar(ext, '=');
    LogHex32(ext, v);
    LogChar(ext, ' ');
}

static void CaptureSnapshot(PLAUREL_USB_EXT ext, const char *tag, ULONG ms) {
    UINT32 cap0 = Rd32(ext->Dwc3Base, XHCI_CAPLENGTH_OFF);
    UINT32 capLen = cap0 & 0xFFU;
    if (capLen < 0x20U || capLen > 0x100U) capLen = 0x20U;
    UINT32 rtsOff = Rd32(ext->Dwc3Base, XHCI_RTSOFF_OFF) & ~0x1FU;
    if (rtsOff < 0x20U || rtsOff > 0x2000U) rtsOff = 0x440U;

    LogStr(ext, "[T+");
    LogDec(ext, ms);
    LogStr(ext, "ms ");
    LogStr(ext, tag);
    LogStr(ext, " rst=");
    LogDec(ext, ext->HcrstSeenCount);
    LogStr(ext, " fix=");
    LogDec(ext, ext->RestoreCount);
    LogStr(ext, "]\r\n  xHCI: ");
    LogKvHex(ext, "CAP0", cap0);
    LogKvHex(ext, "HCS1", Rd32(ext->Dwc3Base, XHCI_HCSPARAMS1_OFF));
    LogKvHex(ext, "HCC1", Rd32(ext->Dwc3Base, XHCI_HCCPARAMS1_OFF));
    LogKvHex(ext, "CMD",  Rd32(ext->Dwc3Base, capLen + XHCI_OP_USBCMD));
    LogKvHex(ext, "STS",  Rd32(ext->Dwc3Base, capLen + XHCI_OP_USBSTS));
    LogKvHex(ext, "CRLO", Rd32(ext->Dwc3Base, capLen + XHCI_OP_CRCR_LO));
    LogKvHex(ext, "CRHI", Rd32(ext->Dwc3Base, capLen + XHCI_OP_CRCR_HI));
    LogKvHex(ext, "DCLO", Rd32(ext->Dwc3Base, capLen + XHCI_OP_DCBAAP_LO));
    LogKvHex(ext, "DCHI", Rd32(ext->Dwc3Base, capLen + XHCI_OP_DCBAAP_HI));
    LogKvHex(ext, "CFG",  Rd32(ext->Dwc3Base, capLen + XHCI_OP_CONFIG));
    LogStr(ext, "\r\n  PORT: ");
    LogKvHex(ext, "P1",   Rd32(ext->Dwc3Base, capLen + XHCI_OP_PORTSC1));
    LogKvHex(ext, "P2",   Rd32(ext->Dwc3Base, capLen + XHCI_OP_PORTSC2));
    LogKvHex(ext, "IMAN", Rd32(ext->Dwc3Base, rtsOff + 0x20U));
    LogKvHex(ext, "IMOD", Rd32(ext->Dwc3Base, rtsOff + 0x24U));
    LogKvHex(ext, "ERSZ", Rd32(ext->Dwc3Base, rtsOff + 0x28U));
    LogKvHex(ext, "ERLO", Rd32(ext->Dwc3Base, rtsOff + 0x38U));
    LogKvHex(ext, "ERHI", Rd32(ext->Dwc3Base, rtsOff + 0x3CU));
    LogStr(ext, "\r\n  DWC3: ");
    LogKvHex(ext, "GSB0", Rd32(ext->Dwc3Base, DWC3_GSBUSCFG0));
    LogKvHex(ext, "GSB1", Rd32(ext->Dwc3Base, DWC3_GSBUSCFG1));
    LogKvHex(ext, "GCTL", Rd32(ext->Dwc3Base, DWC3_GCTL));
    LogKvHex(ext, "GSTS", Rd32(ext->Dwc3Base, DWC3_GSTS));
    LogKvHex(ext, "GUC1", Rd32(ext->Dwc3Base, DWC3_GUCTL1));
    LogKvHex(ext, "SNPS", Rd32(ext->Dwc3Base, DWC3_GSNPSID));
    LogKvHex(ext, "GUCT", Rd32(ext->Dwc3Base, DWC3_GUCTL));
    LogKvHex(ext, "GUC2", Rd32(ext->Dwc3Base, DWC3_GUCTL2));
    LogKvHex(ext, "PHY2", Rd32(ext->Dwc3Base, DWC3_GUSB2PHYCFG0));
    LogKvHex(ext, "PIP3", Rd32(ext->Dwc3Base, DWC3_GUSB3PIPECTL0));
    LogKvHex(ext, "GFLA", Rd32(ext->Dwc3Base, DWC3_GFLADJ));
    LogStr(ext, "\r\n  QCOM: ");
    LogKvHex(ext, "QGEN", Rd32(ext->QscrBase, QSCR_GENERAL_CFG));
    LogKvHex(ext, "QHSP", Rd32(ext->QscrBase, QSCR_HS_PHY_CTRL));
    LogKvHex(ext, "QCGC", Rd32(ext->QscrBase, QSCR_CGCTL));
    LogKvHex(ext, "QPWR", Rd32(ext->QscrBase, QSCR_PWR_EVNT_IRQ_STAT));
    LogKvHex(ext, "QPLL", Rd32(ext->QusbBase, QUSB_PLL_STATUS));
    LogKvHex(ext, "QPOE", Rd32(ext->QusbBase, QUSB_POWER));
    LogKvHex(ext, "GDSC", Rd32(ext->GccBase,  GCC_USB_GDSC));
    LogKvHex(ext, "MSTR", Rd32(ext->GccBase,  GCC_MASTER_CBCR));
    LogKvHex(ext, "UTMI", Rd32(ext->GccBase,  GCC_UTMI_CBCR));
    LogKvHex(ext, "MCMD", Rd32(ext->GccBase,  GCC_MASTER_CMD));
    LogKvHex(ext, "MCFG", Rd32(ext->GccBase,  GCC_MASTER_CFG));
    LogKvHex(ext, "SAXI", Rd32(ext->GccBase,  GCC_SYS_AXI));
    LogKvHex(ext, "CAXI", Rd32(ext->GccBase,  GCC_CFG_AXI));
    LogKvHex(ext, "PAHB", Rd32(ext->GccBase,  GCC_PHY_AHB));
    LogStr(ext, "\r\n");
}

// Return codes for CheckAndRestoreDwc3:
#define DWC3_CHECK_OK            0U
#define DWC3_CHECK_RESTORED      1U
#define DWC3_CHECK_DRIFT_RUNNING 2U

// Check DWC3 global host registers against exact live-working SM6125 Linux baseline.
// ONLY writes DWC3 registers when xHCI is strictly halted and ready:
//   USBCMD: HCRST==0 && RS==0  ((usbcmd & 0x3) == 0)
//   USBSTS: CNR==0 && HCH==1   ((usbsts & 0x801) == 0x1)
// Never mutates live AXI/PHY/DWC3 registers while USBCMD.RS==1 or CNR==1!
static ULONG CheckAndRestoreDwc3(PLAUREL_USB_EXT ext) {
    if (ext->Dwc3Base == NULL) return DWC3_CHECK_OK;
    UINT32 capLen = Rd32(ext->Dwc3Base, XHCI_CAPLENGTH_OFF) & 0xFFU;
    if (capLen < 0x20U || capLen > 0x100U) capLen = 0x20U;
    UINT32 usbcmd = Rd32(ext->Dwc3Base, capLen + XHCI_OP_USBCMD);
    UINT32 usbsts = Rd32(ext->Dwc3Base, capLen + XHCI_OP_USBSTS);

    // Sanity check: only inspect/touch registers if DWC3 core ID looks alive (0x5533xxxx)
    UINT32 snps = Rd32(ext->Dwc3Base, DWC3_GSNPSID);
    if ((snps >> 16) != 0x5533U) return DWC3_CHECK_OK;

    UINT32 gsb0 = Rd32(ext->Dwc3Base, DWC3_GSBUSCFG0);
    UINT32 gsb1 = Rd32(ext->Dwc3Base, DWC3_GSBUSCFG1);
    UINT32 gctl = Rd32(ext->Dwc3Base, DWC3_GCTL);
    UINT32 guc1 = Rd32(ext->Dwc3Base, DWC3_GUCTL1);
    UINT32 guct = Rd32(ext->Dwc3Base, DWC3_GUCTL);
    UINT32 guc2 = Rd32(ext->Dwc3Base, DWC3_GUCTL2);
    UINT32 phy2 = Rd32(ext->Dwc3Base, DWC3_GUSB2PHYCFG0);
    UINT32 pip3 = Rd32(ext->Dwc3Base, DWC3_GUSB3PIPECTL0);
    UINT32 gfla = Rd32(ext->Dwc3Base, DWC3_GFLADJ);

    UINT32 wantPhy2 = (phy2 & 0xFFFFC2B7U) | 0x00002400U;
    UINT32 wantPip3 = pip3 | 0x030E0000U;
    UINT32 wantGuct = (guct & 0x003FFFFFU) | 0x0D00C000U;
    UINT32 wantGuc2 = guc2 | 0x00004000U;
    UINT32 wantGctl = (gctl & 0xFFFFCFFEU) | 0x00001000U;

    BOOLEAN drifted = (gsb0 != TARGET_GSBUSCFG0) || (gsb1 != TARGET_GSBUSCFG1) ||
                      (phy2 != wantPhy2)         || (pip3 != wantPip3) ||
                      (guct != wantGuct)         || (guc1 != TARGET_GUCTL1) ||
                      (guc2 != wantGuc2)         || (gfla != TARGET_GFLADJ) ||
                      (gctl != wantGctl);
    if (!drifted) return DWC3_CHECK_OK;

    // Strictly refuse to mutate DWC3 registers unless xHCI is halted & ready
    if ((usbcmd & 0x3U) != 0U || (usbsts & 0x801U) != 0x1U) {
        return DWC3_CHECK_DRIFT_RUNNING;
    }

    if (gsb0 != TARGET_GSBUSCFG0) Wr32(ext->Dwc3Base, DWC3_GSBUSCFG0, TARGET_GSBUSCFG0);
    if (gsb1 != TARGET_GSBUSCFG1) Wr32(ext->Dwc3Base, DWC3_GSBUSCFG1, TARGET_GSBUSCFG1);
    if (phy2 != wantPhy2)         Wr32(ext->Dwc3Base, DWC3_GUSB2PHYCFG0, wantPhy2);
    if (pip3 != wantPip3)         Wr32(ext->Dwc3Base, DWC3_GUSB3PIPECTL0, wantPip3);
    if (guct != wantGuct)         Wr32(ext->Dwc3Base, DWC3_GUCTL, wantGuct);
    if (guc1 != TARGET_GUCTL1)    Wr32(ext->Dwc3Base, DWC3_GUCTL1, TARGET_GUCTL1);
    if (guc2 != wantGuc2)         Wr32(ext->Dwc3Base, DWC3_GUCTL2, wantGuc2);
    if (gfla != TARGET_GFLADJ)    Wr32(ext->Dwc3Base, DWC3_GFLADJ, TARGET_GFLADJ);
    if (gctl != wantGctl)         Wr32(ext->Dwc3Base, DWC3_GCTL, wantGctl);

    ext->RestoreCount++;
    return DWC3_CHECK_RESTORED;
}

static void FlushLogToDisk(PLAUREL_USB_EXT ext) {
    if (ext->LogLen <= ext->FlushedLen) return;
    static const WCHAR logPath[] = u"\\SystemRoot\\LaurelUsb.log";
    UNICODE_STRING uPath;
    OBJECT_ATTRIBUTES oa;
    IO_STATUS_BLOCK iosb;
    HANDLE hFile = NULL;

    RtlInitUnicodeString(&uPath, logPath);
    ZeroBytes(&oa, sizeof(oa));
    oa.Length = sizeof(oa);
    oa.ObjectName = &uPath;
    oa.Attributes = OBJ_CASE_INSENSITIVE | OBJ_KERNEL_HANDLE;

    NTSTATUS st = ZwCreateFile(
        &hFile,
        SYNCHRONIZE | FILE_APPEND_DATA,
        &oa,
        &iosb,
        NULL,
        FILE_ATTRIBUTE_NORMAL,
        FILE_SHARE_READ,
        FILE_OPEN_IF,
        FILE_SYNCHRONOUS_IO_NONALERT,
        NULL,
        0
    );
    if (!NT_SUCCESS(st) || hFile == NULL) return;

    ULONG toWrite = ext->LogLen - ext->FlushedLen;
    st = ZwWriteFile(hFile, NULL, NULL, NULL, &iosb, ext->LogBuf + ext->FlushedLen, toWrite, NULL, NULL);
    (void)ZwClose(hFile);
    if (NT_SUCCESS(st)) {
        ext->FlushedLen = ext->LogLen;
    }
}

static VOID LaurelUsbWatchThread(PVOID Context) {
    PLAUREL_USB_EXT ext = (PLAUREL_USB_EXT)Context;
    UINT64 start100ns = KeQueryUnbiasedInterruptTime();
    BOOLEAN prevHcrst = FALSE;
    BOOLEAN loggedDriftRunning = FALSE;
    BOOLEAN snapDone[6] = { FALSE, FALSE, FALSE, FALSE, FALSE, FALSE };
    static const ULONG snapMs[6] = { 500U, 1500U, 4000U, 8000U, 15000U, 30000U };
    static const char *const snapTags[6] = { "0.5s", "1.5s", "4s", "8s", "15s", "30s" };

    while (!ext->Stopping) {
        UINT64 now100ns = KeQueryUnbiasedInterruptTime();
        ULONG elapsedMs = (ULONG)((now100ns - start100ns) / 10000ULL);

        UINT32 capLen = Rd32(ext->Dwc3Base, XHCI_CAPLENGTH_OFF) & 0xFFU;
        if (capLen < 0x20U || capLen > 0x100U) capLen = 0x20U;
        UINT32 usbcmd = Rd32(ext->Dwc3Base, capLen + XHCI_OP_USBCMD);
        BOOLEAN inHcrst = ((usbcmd & 0x2U) != 0U);

        if (prevHcrst && !inHcrst) {
            ext->HcrstSeenCount++;
            loggedDriftRunning = FALSE;
            CaptureSnapshot(ext, "POST_HCRST_RAW", elapsedMs);
            ULONG rc = CheckAndRestoreDwc3(ext);
            if (rc == DWC3_CHECK_RESTORED) {
                CaptureSnapshot(ext, "POST_HCRST_FIXED", elapsedMs);
            } else if (rc == DWC3_CHECK_DRIFT_RUNNING) {
                CaptureSnapshot(ext, "POST_HCRST_DRIFT_RUNNING", elapsedMs);
                loggedDriftRunning = TRUE;
            }
            FlushLogToDisk(ext);
        } else if (!inHcrst && elapsedMs < 35000U) {
            ULONG rc = CheckAndRestoreDwc3(ext);
            if (rc == DWC3_CHECK_RESTORED) {
                CaptureSnapshot(ext, "HALTED_DRIFT_FIXED", elapsedMs);
                FlushLogToDisk(ext);
            } else if (rc == DWC3_CHECK_DRIFT_RUNNING && !loggedDriftRunning) {
                CaptureSnapshot(ext, "DRIFT_WHILE_RUNNING", elapsedMs);
                loggedDriftRunning = TRUE;
                FlushLogToDisk(ext);
            }
        }
        prevHcrst = inHcrst;

        for (ULONG i = 0; i < 6U; i++) {
            if (!snapDone[i] && elapsedMs >= snapMs[i]) {
                snapDone[i] = TRUE;
                CaptureSnapshot(ext, snapTags[i], elapsedMs);
                FlushLogToDisk(ext);
            }
        }

        // Fast 1ms poll during first 2s to catch halted post-HCRST window, then 100ms
        LARGE_INTEGER delay100ns = (elapsedMs < 2000U) ? -10000LL : -1000000LL;
        NTSTATUS w = KeWaitForSingleObject(&ext->StopEvent, Executive, KernelMode, FALSE, &delay100ns);
        if (w == STATUS_SUCCESS) break;
    }

    FlushLogToDisk(ext);
    KeSetEvent(&ext->ThreadExited, 0, FALSE);
    PsTerminateSystemThread(STATUS_SUCCESS);
}

static void StopWatchAndUnmap(PLAUREL_USB_EXT ext) {
    ext->Stopping = 1;
    KeSetEvent(&ext->StopEvent, 0, FALSE);
    if (ext->ThreadObj != NULL) {
        (void)KeWaitForSingleObject(ext->ThreadObj, Executive, KernelMode, FALSE, NULL);
        ObfDereferenceObject(ext->ThreadObj);
        ext->ThreadObj = NULL;
    } else if (ext->ThreadSpawned) {
        (void)KeWaitForSingleObject(&ext->ThreadExited, Executive, KernelMode, FALSE, NULL);
    }
    ext->ThreadSpawned = FALSE;

    if (ext->Dwc3Base != NULL) { MmUnmapIoSpace((PVOID)ext->Dwc3Base, DWC3_PHYS_LEN); ext->Dwc3Base = NULL; }
    if (ext->QscrBase != NULL) { MmUnmapIoSpace((PVOID)ext->QscrBase, QSCRATCH_PHYS_LEN); ext->QscrBase = NULL; }
    if (ext->QusbBase != NULL) { MmUnmapIoSpace((PVOID)ext->QusbBase, QUSB_PHYS_LEN); ext->QusbBase = NULL; }
    if (ext->GccBase  != NULL) { MmUnmapIoSpace((PVOID)ext->GccBase,  GCC_USB_PHYS_LEN); ext->GccBase = NULL; }
}

static NTSTATUS StartCompletion(PDEVICE_OBJECT DevObj, PIRP Irp, PVOID Context) {
    (void)DevObj; (void)Irp;
    KeSetEvent((PKEVENT)Context, 0, FALSE);
    return STATUS_MORE_PROCESSING_REQUIRED;
}

static NTSTATUS FilterStartDevice(PDEVICE_OBJECT DevObj, PIRP Irp) {
    PLAUREL_USB_EXT ext = (PLAUREL_USB_EXT)DevObj->DeviceExtension;
    KEVENT done;
    KeInitializeEvent(&done, NotificationEvent, FALSE);

    IoCopyCurrentIrpStackLocationToNext(Irp);
    IoSetCompletionRoutine(Irp, StartCompletion, &done);
    NTSTATUS status = IofCallDriver(ext->LowerDevObj, Irp);
    if (status == STATUS_PENDING) {
        (void)KeWaitForSingleObject(&done, Executive, KernelMode, FALSE, NULL);
        status = Irp->IoStatus.Status;
    }

    if (NT_SUCCESS(status)) {
        StopWatchAndUnmap(ext);
        ext->Stopping = 0;
        ext->RestoreCount = 0;
        ext->HcrstSeenCount = 0;
        ext->LogLen = 0;
        ext->FlushedLen = 0;
        KeInitializeEvent(&ext->StopEvent, NotificationEvent, FALSE);
        KeInitializeEvent(&ext->ThreadExited, NotificationEvent, FALSE);

        ext->Dwc3Base = (volatile UINT32 *)MmMapIoSpace(DWC3_PHYS_BASE, DWC3_PHYS_LEN, MmNonCached);
        ext->QscrBase = (volatile UINT32 *)MmMapIoSpace(QSCRATCH_PHYS_BASE, QSCRATCH_PHYS_LEN, MmNonCached);
        ext->QusbBase = (volatile UINT32 *)MmMapIoSpace(QUSB_PHYS_BASE, QUSB_PHYS_LEN, MmNonCached);
        ext->GccBase  = (volatile UINT32 *)MmMapIoSpace(GCC_USB_PHYS_BASE, GCC_USB_PHYS_LEN, MmNonCached);

        if (ext->Dwc3Base != NULL) {
            LogStr(ext, "=== LaurelUsbFix v1 START ===\r\n");
            CaptureSnapshot(ext, "BEFORE_XHCI", 0);
            HANDLE th = NULL;
            NTSTATUS ts = PsCreateSystemThread(&th, THREAD_ALL_ACCESS, NULL, NULL, NULL, LaurelUsbWatchThread, ext);
            if (NT_SUCCESS(ts)) {
                ext->ThreadSpawned = TRUE;
                if (!NT_SUCCESS(ObReferenceObjectByHandle(th, THREAD_ALL_ACCESS, NULL, KernelMode, &ext->ThreadObj, NULL))) {
                    ext->ThreadObj = NULL;
                }
                (void)ZwClose(th);
            }
        }
    }

    Irp->IoStatus.Status = status;
    IofCompleteRequest(Irp, IO_NO_INCREMENT);
    return status;
}

static NTSTATUS FilterPnp(PDEVICE_OBJECT DevObj, PIRP Irp) {
    PLAUREL_USB_EXT ext = (PLAUREL_USB_EXT)DevObj->DeviceExtension;
    PIO_STACK_LOCATION sp = IoGetCurrentIrpStackLocation(Irp);

    if (sp->MinorFunction == IRP_MN_START_DEVICE) {
        return FilterStartDevice(DevObj, Irp);
    }
    if (sp->MinorFunction == IRP_MN_REMOVE_DEVICE) {
        StopWatchAndUnmap(ext);
        PDEVICE_OBJECT lower = ext->LowerDevObj;
        IoSkipCurrentIrpStackLocation(Irp);
        NTSTATUS st = IofCallDriver(lower, Irp);
        IoDetachDevice(lower);
        IoDeleteDevice(DevObj);
        return st;
    }
    if (sp->MinorFunction == IRP_MN_SURPRISE_REMOVAL || sp->MinorFunction == IRP_MN_STOP_DEVICE) {
        StopWatchAndUnmap(ext);
    }
    IoSkipCurrentIrpStackLocation(Irp);
    return IofCallDriver(ext->LowerDevObj, Irp);
}

static NTSTATUS FilterPower(PDEVICE_OBJECT DevObj, PIRP Irp) {
    PLAUREL_USB_EXT ext = (PLAUREL_USB_EXT)DevObj->DeviceExtension;
    PoStartNextPowerIrp(Irp);
    IoSkipCurrentIrpStackLocation(Irp);
    return PoCallDriver(ext->LowerDevObj, Irp);
}

static NTSTATUS FilterPassThrough(PDEVICE_OBJECT DevObj, PIRP Irp) {
    PLAUREL_USB_EXT ext = (PLAUREL_USB_EXT)DevObj->DeviceExtension;
    IoSkipCurrentIrpStackLocation(Irp);
    return IofCallDriver(ext->LowerDevObj, Irp);
}

static NTSTATUS FilterAddDevice(PDRIVER_OBJECT DriverObject, PDEVICE_OBJECT PhysicalDeviceObject) {
    PDEVICE_OBJECT fdo = NULL;
    NTSTATUS status = IoCreateDevice(
        DriverObject,
        sizeof(LAUREL_USB_EXT),
        NULL,
        FILE_DEVICE_UNKNOWN,
        0,
        FALSE,
        &fdo
    );
    if (!NT_SUCCESS(status) || fdo == NULL) return status;

    PLAUREL_USB_EXT ext = (PLAUREL_USB_EXT)fdo->DeviceExtension;
    ZeroBytes(ext, sizeof(*ext));
    KeInitializeEvent(&ext->StopEvent, NotificationEvent, FALSE);
    KeInitializeEvent(&ext->ThreadExited, NotificationEvent, FALSE);

    ext->LowerDevObj = IoAttachDeviceToDeviceStack(fdo, PhysicalDeviceObject);
    if (ext->LowerDevObj == NULL) {
        IoDeleteDevice(fdo);
        return STATUS_NO_SUCH_DEVICE;
    }

    fdo->Flags |= (ext->LowerDevObj->Flags & (DO_BUFFERED_IO | DO_DIRECT_IO | DO_POWER_PAGABLE));
    fdo->Flags &= ~DO_DEVICE_INITIALIZING;
    return STATUS_SUCCESS;
}

static VOID FilterUnload(PDRIVER_OBJECT DriverObject) {
    (void)DriverObject;
}

NTSTATUS DriverEntry(PDRIVER_OBJECT DriverObject, PUNICODE_STRING RegistryPath);

// Force lld-link to emit a real .reloc (DIR64) section for ARM64 MmLoadSystemImage.
void (*const g_RelocAnchor[2])(void) = {
    (void (*)(void))&DriverEntry,
    (void (*)(void))&FilterAddDevice,
};

NTSTATUS DriverEntry(PDRIVER_OBJECT DriverObject, PUNICODE_STRING RegistryPath) {
    (void)RegistryPath;
    void (*const volatile *anchor)(void) = g_RelocAnchor;
    (void)anchor[0];

    for (ULONG i = 0; i <= 0x1BU; i++) {
        DriverObject->MajorFunction[i] = FilterPassThrough;
    }
    DriverObject->MajorFunction[IRP_MJ_PNP]   = FilterPnp;
    DriverObject->MajorFunction[IRP_MJ_POWER] = FilterPower;
    DriverObject->DriverExtension->AddDevice  = FilterAddDevice;
    DriverObject->DriverUnload                = FilterUnload;
    return STATUS_SUCCESS;
}
