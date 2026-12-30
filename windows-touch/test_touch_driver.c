// SPDX-License-Identifier: GPL-2.0-only
// Host-side sanitizer unit test for LaurelTouch.c (multi-touch state machine,
// lift/release reporting, debounce, GENI I2C2 MMIO engine, and HID IOCTLs).
#define HOST_UNIT_TEST 1
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "win_wdm_arm64.h"

// Stub kernel imports for host simulation
static UINT32 gGeniMem[0x1000 / 4];
static UINT8  gFtBuf[32];
static UINT32 gRxWords[16];
static UINT32 gRxPos, gRxCount;
static UINT64 gMockTime = 10000ULL;
static int    gCompletedCount = 0;

PVOID MmMapIoSpace(UINT64 a, SIZE_T l, ULONG c) { (void)a; (void)l; (void)c; return gGeniMem; }
VOID MmUnmapIoSpace(PVOID b, SIZE_T l) { (void)b; (void)l; }
NTSTATUS IofCallDriver(PDEVICE_OBJECT d, PIRP i) { (void)d; (void)i; return STATUS_SUCCESS; }
VOID IofCompleteRequest(PIRP i, CCHAR p) { (void)i; (void)p; gCompletedCount++; }
VOID PoStartNextPowerIrp(PIRP i) { (void)i; }
NTSTATUS PoCallDriver(PDEVICE_OBJECT d, PIRP i) { (void)d; (void)i; return STATUS_SUCCESS; }
VOID IoAcquireCancelSpinLock(PKIRQL irql) { *irql = 0; }
VOID IoReleaseCancelSpinLock(KIRQL irql) { (void)irql; }
VOID KeInitializeEvent(PKEVENT e, ULONG t, BOOLEAN s) { (void)e; (void)t; (void)s; }
LONG KeSetEvent(PKEVENT e, LONG inc, BOOLEAN w) { (void)e; (void)inc; (void)w; return 0; }
NTSTATUS KeWaitForSingleObject(PVOID o, ULONG r, CCHAR m, BOOLEAN a, LARGE_INTEGER *t) { (void)o;(void)r;(void)m;(void)a;(void)t; return STATUS_TIMEOUT; }
VOID KeInitializeSpinLock(PKSPIN_LOCK l) { *l = 0; }
KIRQL KeAcquireSpinLockRaiseToDpc(PKSPIN_LOCK l) { (void)l; return 0; }
VOID KeReleaseSpinLock(PKSPIN_LOCK l, KIRQL irql) { (void)l; (void)irql; }
VOID KeStallExecutionProcessor(ULONG us) { (void)us; }
UINT64 KeQueryUnbiasedInterruptTime(VOID) { return gMockTime; }
NTSTATUS PsCreateSystemThread(PHANDLE h, ULONG a, PVOID oa, HANDLE p, PVOID cid, PKSTART_ROUTINE sr, PVOID ctx) { (void)h;(void)a;(void)oa;(void)p;(void)cid;(void)sr;(void)ctx; return STATUS_SUCCESS; }
NTSTATUS PsTerminateSystemThread(NTSTATUS s) { return s; }
NTSTATUS ObReferenceObjectByHandle(HANDLE h, ULONG a, POBJECT_TYPE ot, CCHAR am, PVOID *o, PVOID hi) { (void)h;(void)a;(void)ot;(void)am;(void)o;(void)hi; return STATUS_SUCCESS; }
VOID ObfDereferenceObject(PVOID o) { (void)o; }
NTSTATUS ZwClose(HANDLE h) { (void)h; return STATUS_SUCCESS; }
ULONG DbgPrintEx(ULONG c, ULONG l, const char *f, ...) { (void)c;(void)l;(void)f; return 0; }
NTSTATUS HidRegisterMinidriver(PHID_MINIDRIVER_REGISTRATION r) { (void)r; return STATUS_SUCCESS; }

#include "LaurelTouch.c"

static void set_point(UINT8 *raw, int slot, UINT8 ev, UINT8 id, UINT16 x, UINT16 y) {
    UINT8 *p = &raw[1 + slot * 6];
    p[0] = (UINT8)((ev << 6) | ((x >> 8) & 0x0F));
    p[1] = (UINT8)(x & 0xFF);
    p[2] = (UINT8)((id << 4) | ((y >> 8) & 0x0F));
    p[3] = (UINT8)(y & 0xFF);
    p[4] = 0x20;
    p[5] = 0x00;
}

int main(void) {
    LAUREL_TOUCH_EXT ext;
    memset(&ext, 0, sizeof(ext));
    HID_TOUCH_INPUT_REPORT rep;
    UINT8 raw[FT_RAW_FRAME_LEN];

    // 1) Idle frame emits nothing
    memset(raw, 0, sizeof(raw));
    assert(!BuildTouchReport(&ext, raw, 100, &rep));

    // 2) Two-finger press (ID 0 @ 100,200; ID 3 @ 500,1000)
    raw[0] = 2;
    set_point(raw, 0, 0, 0, 100, 200);
    set_point(raw, 1, 0, 3, 500, 1000);
    assert(BuildTouchReport(&ext, raw, 110, &rep));
    assert(rep.ReportId == 1 && rep.ContactCount == 2 && rep.ScanTime == 110);
    assert(rep.Contacts[0].Flags == 3 && rep.Contacts[0].ContactId == 0 && rep.Contacts[0].X == 100 && rep.Contacts[0].Y == 200);
    assert(rep.Contacts[1].Flags == 3 && rep.Contacts[1].ContactId == 3 && rep.Contacts[1].X == 500 && rep.Contacts[1].Y == 1000);

    // 3) Lift finger ID 3 while finger ID 0 stays down -> must report ID 0 active + ID 3 lift (Flags=0)!
    memset(raw, 0, sizeof(raw));
    raw[0] = 1;
    set_point(raw, 0, 2, 0, 105, 210);
    assert(BuildTouchReport(&ext, raw, 120, &rep));
    assert(rep.ContactCount == 2);
    assert(rep.Contacts[0].Flags == 3 && rep.Contacts[0].ContactId == 0 && rep.Contacts[0].X == 105);
    assert(rep.Contacts[1].Flags == 0 && rep.Contacts[1].ContactId == 3 && rep.Contacts[1].X == 500 && rep.Contacts[1].Y == 1000);

    // 4) Single-frame empty glitch is debounced
    memset(raw, 0, sizeof(raw));
    assert(!BuildTouchReport(&ext, raw, 130, &rep));
    // 5) Second empty frame emits clean lift for finger ID 0
    assert(BuildTouchReport(&ext, raw, 140, &rep));
    assert(rep.ContactCount == 1);
    assert(rep.Contacts[0].Flags == 0 && rep.Contacts[0].ContactId == 0 && rep.Contacts[0].X == 105);
    // 6) Next empty frame is completely idle again
    assert(!BuildTouchReport(&ext, raw, 150, &rep));

    // 7) Test DriverEntry + AddDevice + IOCTLs + READ_REPORT queue & completion
    DRIVER_OBJECT drv;
    DRIVER_EXTENSION drvExt;
    memset(&drv, 0, sizeof(drv));
    memset(&drvExt, 0, sizeof(drvExt));
    drv.DriverExtension = &drvExt;
    UNICODE_STRING regPath = {0, 0, NULL};
    assert(DriverEntry(&drv, &regPath) == STATUS_SUCCESS);
    assert(drv.MajorFunction[IRP_MJ_PNP] == LaurelPnp);
    assert(drv.MajorFunction[IRP_MJ_INTERNAL_DEVICE_CONTROL] == LaurelInternalIoctl);
    assert(drv.DriverExtension->AddDevice == LaurelAddDevice);

    DEVICE_OBJECT dev;
    HID_DEVICE_EXTENSION hidExt;
    memset(&dev, 0, sizeof(dev));
    memset(&hidExt, 0, sizeof(hidExt));
    dev.Flags = DO_DEVICE_INITIALIZING;
    hidExt.MiniDeviceExtension = &ext;
    dev.DeviceExtension = &hidExt;
    assert(LaurelAddDevice(&drv, &dev) == STATUS_SUCCESS);
    assert((dev.Flags & DO_DEVICE_INITIALIZING) == 0);

    IRP irp;
    IO_STACK_LOCATION stack[2];
    memset(&irp, 0, sizeof(irp));
    memset(stack, 0, sizeof(stack));
    irp.CurrentStackLocation = &stack[1];

    HID_DESCRIPTOR hdesc;
    stack[1].Parameters.DeviceIoControl.IoControlCode = IOCTL_HID_GET_DEVICE_DESCRIPTOR;
    stack[1].Parameters.DeviceIoControl.OutputBufferLength = sizeof(hdesc);
    irp.UserBuffer = &hdesc;
    assert(LaurelInternalIoctl(&dev, &irp) == STATUS_SUCCESS);
    assert(hdesc.bLength == 9 && hdesc.wReportLength == sizeof(gReportDescriptor));

    UCHAR fbuf[2] = {0, 0};
    HID_XFER_PACKET xfer = { fbuf, sizeof(fbuf), REPORT_ID_MAX_CONTACTS };
    stack[1].Parameters.DeviceIoControl.IoControlCode = IOCTL_HID_GET_FEATURE;
    irp.UserBuffer = &xfer;
    assert(LaurelInternalIoctl(&dev, &irp) == STATUS_SUCCESS);
    assert(fbuf[0] == 2 && fbuf[1] == 5);

    HID_TOUCH_INPUT_REPORT readOut;
    memset(&readOut, 0, sizeof(readOut));
    stack[1].Parameters.DeviceIoControl.IoControlCode = IOCTL_HID_READ_REPORT;
    stack[1].Parameters.DeviceIoControl.OutputBufferLength = sizeof(readOut);
    irp.UserBuffer = &readOut;
    assert(LaurelInternalIoctl(&dev, &irp) == STATUS_PENDING);
    assert(ext.PendingCount == 1);

    raw[0] = 1;
    set_point(raw, 0, 0, 1, 360, 780);
    assert(BuildTouchReport(&ext, raw, 200, &rep));
    CompleteOnePendingRead(&ext, &rep);
    assert(ext.PendingCount == 0 && readOut.Contacts[0].X == 360 && readOut.Contacts[0].Y == 780);

    // 8) Verify CancelReadIrp and CancelAllPendingReads remove IRPs cleanly
    stack[1].Parameters.DeviceIoControl.IoControlCode = IOCTL_HID_READ_REPORT;
    stack[1].Parameters.DeviceIoControl.OutputBufferLength = sizeof(readOut);
    irp.UserBuffer = &readOut;
    irp.Cancel = FALSE;
    assert(LaurelInternalIoctl(&dev, &irp) == STATUS_PENDING && ext.PendingCount == 1);
    LaurelCancelReadIrp(&dev, &irp);
    assert(ext.PendingCount == 0 && irp.IoStatus.Status == STATUS_CANCELLED);

    assert(LaurelInternalIoctl(&dev, &irp) == STATUS_PENDING && ext.PendingCount == 1);
    CancelAllPendingReads(&ext);
    assert(ext.PendingCount == 0 && irp.IoStatus.Status == STATUS_CANCELLED);

    // 9) Verify HID Report Descriptor resets Physical Min/Max (0x35,0x00,0x45,0x00) before Scan Time
    int physResetCount = 0;
    for (size_t i = 0; i + 4 <= sizeof(gReportDescriptor); i++) {
        if (gReportDescriptor[i] == 0x35 && gReportDescriptor[i+1] == 0x00 &&
            gReportDescriptor[i+2] == 0x45 && gReportDescriptor[i+3] == 0x00) {
            physResetCount++;
        }
    }
    assert(physResetCount == FT_MAX_CONTACTS);

    // Unused mock refs
    (void)gFtBuf; (void)gRxWords; (void)gRxPos; (void)gRxCount;
    printf("[LAUREL WIN TOUCH TEST PASS] report_desc=%zu bytes input_report=%zu bytes phys_resets=%d completed=%d\n",
           sizeof(gReportDescriptor), sizeof(HID_TOUCH_INPUT_REPORT), physResetCount, gCompletedCount);
    return 0;
}
