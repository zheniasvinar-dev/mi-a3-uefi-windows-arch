// Host ASan+UBSan unit test for LaurelUsbFix.c
#define HOST_UNIT_TEST 1
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "../windows-touch/win_wdm_arm64.h"

static UINT32 g_fake_dwc3[0x10000 / 4];
static UINT32 g_fake_qscr[0x1000 / 4];
static UINT32 g_fake_qusb[0x1000 / 4];
static UINT32 g_fake_gcc[0x4000 / 4];

NTSTATUS IoCreateDevice(PDRIVER_OBJECT a, ULONG b, PUNICODE_STRING c, ULONG d, ULONG e, BOOLEAN f, PDEVICE_OBJECT *g) {
    (void)a;(void)b;(void)c;(void)d;(void)e;(void)f;(void)g; return STATUS_SUCCESS;
}
VOID IoDeleteDevice(PDEVICE_OBJECT a) { (void)a; }
PDEVICE_OBJECT IoAttachDeviceToDeviceStack(PDEVICE_OBJECT a, PDEVICE_OBJECT b) { (void)a; return b; }
VOID IoDetachDevice(PDEVICE_OBJECT a) { (void)a; }
NTSTATUS IofCallDriver(PDEVICE_OBJECT a, PIRP b) { (void)a;(void)b; return STATUS_SUCCESS; }
VOID IofCompleteRequest(PIRP a, CCHAR b) { (void)a;(void)b; }
NTSTATUS PoCallDriver(PDEVICE_OBJECT a, PIRP b) { (void)a;(void)b; return STATUS_SUCCESS; }
VOID PoStartNextPowerIrp(PIRP a) { (void)a; }
VOID KeInitializeEvent(PKEVENT a, ULONG b, BOOLEAN c) { (void)a;(void)b;(void)c; }
LONG KeSetEvent(PKEVENT a, LONG b, BOOLEAN c) { (void)a;(void)b;(void)c; return 0; }
NTSTATUS KeWaitForSingleObject(PVOID a, ULONG b, CCHAR c, BOOLEAN d, LARGE_INTEGER *e) { (void)a;(void)b;(void)c;(void)d;(void)e; return STATUS_SUCCESS; }
PVOID MmMapIoSpace(UINT64 pa, SIZE_T len, ULONG ct) {
    (void)len;(void)ct;
    if (pa == 0x04E00000ULL) return g_fake_dwc3;
    if (pa == 0x04EF8800ULL) return g_fake_qscr;
    if (pa == 0x01613000ULL) return g_fake_qusb;
    if (pa == 0x0141A000ULL) return g_fake_gcc;
    return NULL;
}
VOID MmUnmapIoSpace(PVOID va, SIZE_T len) { (void)va;(void)len; }
NTSTATUS PsCreateSystemThread(PHANDLE a, ULONG b, PVOID c, HANDLE d, PVOID e, PKSTART_ROUTINE f, PVOID g) { (void)a;(void)b;(void)c;(void)d;(void)e;(void)f;(void)g; return STATUS_SUCCESS; }
NTSTATUS PsTerminateSystemThread(NTSTATUS a) { return a; }
NTSTATUS ObReferenceObjectByHandle(HANDLE a, ULONG b, POBJECT_TYPE c, CCHAR d, PVOID *e, PVOID f) { (void)a;(void)b;(void)c;(void)d;(void)e;(void)f; return STATUS_SUCCESS; }
VOID ObfDereferenceObject(PVOID a) { (void)a; }
NTSTATUS ZwClose(HANDLE a) { (void)a; return STATUS_SUCCESS; }
UINT64 KeQueryUnbiasedInterruptTime(VOID) { return 10000000ULL; }
VOID RtlInitUnicodeString(PUNICODE_STRING dst, const WCHAR *src) { (void)dst;(void)src; }
NTSTATUS ZwCreateFile(HANDLE *a, ULONG b, void *c, PIO_STATUS_BLOCK d, LARGE_INTEGER *e, ULONG f, ULONG g, ULONG h, ULONG i, PVOID j, ULONG k) {
    (void)b;(void)c;(void)d;(void)e;(void)f;(void)g;(void)h;(void)i;(void)j;(void)k; *a = (HANDLE)1; return STATUS_SUCCESS;
}
NTSTATUS ZwWriteFile(HANDLE a, HANDLE b, PVOID c, PVOID d, PIO_STATUS_BLOCK e, PVOID f, ULONG g, LARGE_INTEGER *h, ULONG *i) {
    (void)a;(void)b;(void)c;(void)d;(void)e;(void)f;(void)g;(void)h;(void)i; return STATUS_SUCCESS;
}

#include "LaurelUsbFix.c"

int main(void) {
    LAUREL_USB_EXT ext;
    memset(&ext, 0, sizeof(ext));
    memset(g_fake_dwc3, 0, sizeof(g_fake_dwc3));
    ext.Dwc3Base = g_fake_dwc3;
    ext.QscrBase = g_fake_qscr;
    ext.QusbBase = g_fake_qusb;
    ext.GccBase  = g_fake_gcc;

    g_fake_dwc3[XHCI_CAPLENGTH_OFF >> 2] = 0x01100020U;
    g_fake_dwc3[DWC3_GSNPSID >> 2] = 0x5533330AU;

    // 1. HCRST active -> must NOT mutate
    g_fake_dwc3[(0x20 + XHCI_OP_USBCMD) >> 2] = 0x00000002U;
    g_fake_dwc3[(0x20 + XHCI_OP_USBSTS) >> 2] = 0x00000801U;
    assert(CheckAndRestoreDwc3(&ext) == DWC3_CHECK_DRIFT_RUNNING);
    assert(g_fake_dwc3[DWC3_GSBUSCFG0 >> 2] == 0U);

    // 2. RS=1 (live DMA running) -> must NOT mutate!
    g_fake_dwc3[(0x20 + XHCI_OP_USBCMD) >> 2] = 0x00000001U;
    g_fake_dwc3[(0x20 + XHCI_OP_USBSTS) >> 2] = 0x00000000U;
    assert(CheckAndRestoreDwc3(&ext) == DWC3_CHECK_DRIFT_RUNNING);
    assert(g_fake_dwc3[DWC3_GSBUSCFG0 >> 2] == 0U);

    // 3. Halted & CNR=1 (still resetting) -> must NOT mutate!
    g_fake_dwc3[(0x20 + XHCI_OP_USBCMD) >> 2] = 0x00000000U;
    g_fake_dwc3[(0x20 + XHCI_OP_USBSTS) >> 2] = 0x00000801U;
    assert(CheckAndRestoreDwc3(&ext) == DWC3_CHECK_DRIFT_RUNNING);
    assert(g_fake_dwc3[DWC3_GSBUSCFG0 >> 2] == 0U);

    // 4. Halted & Ready (RS=0, HCRST=0, CNR=0, HCH=1) -> safe to restore!
    g_fake_dwc3[(0x20 + XHCI_OP_USBCMD) >> 2] = 0x00000000U;
    g_fake_dwc3[(0x20 + XHCI_OP_USBSTS) >> 2] = 0x00000001U;
    assert(CheckAndRestoreDwc3(&ext) == DWC3_CHECK_RESTORED);
    assert(ext.RestoreCount == 1);
    assert(g_fake_dwc3[DWC3_GSBUSCFG0 >> 2] == TARGET_GSBUSCFG0);
    assert(g_fake_dwc3[DWC3_GSBUSCFG1 >> 2] == TARGET_GSBUSCFG1);
    assert(g_fake_dwc3[DWC3_GUCTL1 >> 2] == TARGET_GUCTL1);
    assert(g_fake_dwc3[DWC3_GFLADJ >> 2] == TARGET_GFLADJ);
    assert((g_fake_dwc3[DWC3_GCTL >> 2] & 0x3001U) == 0x1000U);

    // 5. No drift -> DWC3_CHECK_OK
    assert(CheckAndRestoreDwc3(&ext) == DWC3_CHECK_OK);
    assert(ext.RestoreCount == 1);

    CaptureSnapshot(&ext, "UNIT_TEST", 1234);
    assert(ext.LogLen > 100 && ext.LogLen < sizeof(ext.LogBuf));
    assert(strstr(ext.LogBuf, "GSB0=2222000E") != NULL);
    assert(strstr(ext.LogBuf, "GUC1=850C1802") != NULL);
    printf("[LAUREL USB FILTER TEST PASS] log_len=%u restores=%u\n", ext.LogLen, ext.RestoreCount);
    return 0;
}
