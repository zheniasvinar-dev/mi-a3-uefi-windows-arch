// Host ASan+UBSan unit test for LaurelUsbFix.c (v2 Diagnostic)
#define HOST_UNIT_TEST 1
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "../windows-touch/win_wdm_arm64.h"

static UINT32 g_fake_dwc3[0x10000 / 4];
static UINT32 g_fake_qscr[0x0800 / 4];
static UINT32 g_fake_qusb[0x1000 / 4];
static UINT32 g_fake_gcc[0x4000 / 4];
static UINT32 g_fake_gicd[0x1000 / 4];
static UINT32 g_fake_spmi_core[0x2000 / 4];
static UINT32 g_fake_spmi_cnfg[0x1000 / 4];
static UINT32 g_fake_spmi_obs[0x10000 / 4];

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
VOID KeStallExecutionProcessor(ULONG us) { (void)us; }
NTSTATUS KeWaitForSingleObject(PVOID a, ULONG b, CCHAR c, BOOLEAN d, LARGE_INTEGER *e) { (void)a;(void)b;(void)c;(void)d;(void)e; return STATUS_SUCCESS; }
PVOID MmMapIoSpace(UINT64 pa, SIZE_T len, ULONG ct) {
    (void)len;(void)ct;
    if (pa == 0x04E00000ULL) return g_fake_dwc3;
    if (pa == 0x04EF8800ULL) return g_fake_qscr;
    if (pa == 0x01613000ULL) return g_fake_qusb;
    if (pa == 0x0141A000ULL) return g_fake_gcc;
    if (pa == 0x0F200000ULL) return g_fake_gicd;
    if (pa == 0x01C40000ULL) return g_fake_spmi_core;
    if (pa == 0x01C0A000ULL) return g_fake_spmi_cnfg;
    if (pa == 0x03E00000ULL) return g_fake_spmi_obs;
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
    memset(g_fake_spmi_core, 0, sizeof(g_fake_spmi_core));
    memset(g_fake_spmi_cnfg, 0, sizeof(g_fake_spmi_cnfg));
    memset(g_fake_spmi_obs, 0, sizeof(g_fake_spmi_obs));
    ext.Dwc3Base = g_fake_dwc3;
    ext.QscrBase = g_fake_qscr;
    ext.QusbBase = g_fake_qusb;
    ext.GccBase  = g_fake_gcc;
    ext.GicdBase = g_fake_gicd;
    ext.SpmiObsBase = g_fake_spmi_obs;

    // Seed fake PMI632 APIDs: OTG=10, USBIN=11, TYPEC=12
    g_fake_spmi_core[(0x0900 + 4 * 10) >> 2] = (PMI632_PPID_OTG << 8);
    g_fake_spmi_core[(0x0900 + 4 * 11) >> 2] = (PMI632_PPID_USBIN << 8);
    g_fake_spmi_core[(0x0900 + 4 * 12) >> 2] = (PMI632_PPID_TYPEC << 8);
    ext.ApidOtg = FindSpmiApid(g_fake_spmi_core, g_fake_spmi_cnfg, PMI632_PPID_OTG);
    ext.ApidUsbIn = FindSpmiApid(g_fake_spmi_core, g_fake_spmi_cnfg, PMI632_PPID_USBIN);
    ext.ApidTypec = FindSpmiApid(g_fake_spmi_core, g_fake_spmi_cnfg, PMI632_PPID_TYPEC);
    assert(ext.ApidOtg == 10 && ext.ApidUsbIn == 11 && ext.ApidTypec == 12);

    // Mark observer channels done with dummy values
    for (UINT32 a = 10; a <= 12; a++) {
        g_fake_spmi_obs[(0x80 * a + 0x08) >> 2] = 1U;
        g_fake_spmi_obs[(0x80 * a + 0x18) >> 2] = 0xA0U + a;
    }

    g_fake_dwc3[XHCI_CAPLENGTH_OFF >> 2] = 0x01100020U;
    g_fake_dwc3[DWC3_GSNPSID >> 2] = 0x5533330AU;
    g_fake_gicd[GICD_ISENABLER8 >> 2] = 0x80000000U;

    // 1. HCRST / RS=1 / CNR=1 must NOT mutate
    g_fake_dwc3[(0x20 + XHCI_OP_USBCMD) >> 2] = 0x00000002U;
    g_fake_dwc3[(0x20 + XHCI_OP_USBSTS) >> 2] = 0x00000801U;
    assert(CheckAndRestoreDwc3(&ext) == DWC3_CHECK_DRIFT_RUNNING);
    g_fake_dwc3[(0x20 + XHCI_OP_USBCMD) >> 2] = 0x00000001U;
    g_fake_dwc3[(0x20 + XHCI_OP_USBSTS) >> 2] = 0x00000000U;
    assert(CheckAndRestoreDwc3(&ext) == DWC3_CHECK_DRIFT_RUNNING);
    g_fake_dwc3[(0x20 + XHCI_OP_USBCMD) >> 2] = 0x00000000U;
    g_fake_dwc3[(0x20 + XHCI_OP_USBSTS) >> 2] = 0x00000801U;
    assert(CheckAndRestoreDwc3(&ext) == DWC3_CHECK_DRIFT_RUNNING);

    // 2. Halted & ready -> restore
    g_fake_dwc3[(0x20 + XHCI_OP_USBSTS) >> 2] = 0x00000001U;
    assert(CheckAndRestoreDwc3(&ext) == DWC3_CHECK_RESTORED);
    assert(CheckAndRestoreDwc3(&ext) == DWC3_CHECK_OK);

    CaptureSnapshot(&ext, "UNIT_V2", 1234);
    assert(strstr(ext.LogBuf, "EN8=80000000") != NULL);
    assert(strstr(ext.LogBuf, "OTGS=AA") != NULL);
    assert(strstr(ext.LogBuf, "EBLO=") != NULL);
    printf("[LAUREL USB FILTER V2 TEST PASS] log_len=%u restores=%u\n", ext.LogLen, ext.RestoreCount);
    return 0;
}
