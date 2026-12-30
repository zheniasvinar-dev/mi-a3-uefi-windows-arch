// SPDX-License-Identifier: GPL-2.0-only
// Minimal self-contained ARM64 Windows 10 WDM + HIDCLASS ABI definitions.
// Every struct offset below was verified directly against Mi A3 Windows 10
// 19045 ARM64 hidusb.sys, hidclass.sys, usbxhci.sys, and ntoskrnl.exe.
#ifndef WIN_WDM_ARM64_H
#define WIN_WDM_ARM64_H

#include <stdint.h>
#include <stddef.h>

typedef uint8_t  UCHAR, BOOLEAN, UINT8;
typedef uint16_t USHORT, WCHAR, UINT16;
typedef uint32_t ULONG, UINT32;
typedef uint64_t ULONGLONG, ULONG_PTR, SIZE_T, UINT64;
typedef int8_t   CCHAR, CHAR;
typedef int32_t  LONG, NTSTATUS;
typedef int64_t  LONGLONG, LARGE_INTEGER;
typedef void     VOID, *PVOID;
typedef UCHAR    KIRQL, *PKIRQL;
typedef ULONG_PTR KSPIN_LOCK, *PKSPIN_LOCK;
typedef PVOID    HANDLE, *PHANDLE, POBJECT_TYPE;

#define TRUE  1
#define FALSE 0

#define NT_SUCCESS(Status) (((NTSTATUS)(Status)) >= 0)
#define STATUS_SUCCESS                    ((NTSTATUS)0x00000000L)
#define STATUS_PENDING                    ((NTSTATUS)0x00000103L)
#define STATUS_TIMEOUT                    ((NTSTATUS)0x00000102L)
#define STATUS_UNSUCCESSFUL               ((NTSTATUS)0xC0000001L)
#define STATUS_NOT_IMPLEMENTED            ((NTSTATUS)0xC0000002L)
#define STATUS_INVALID_PARAMETER          ((NTSTATUS)0xC000000DL)
#define STATUS_NO_SUCH_DEVICE             ((NTSTATUS)0xC000000EL)
#define STATUS_MORE_PROCESSING_REQUIRED   ((NTSTATUS)0xC0000016L)
#define STATUS_BUFFER_TOO_SMALL           ((NTSTATUS)0xC0000023L)
#define STATUS_INSUFFICIENT_RESOURCES     ((NTSTATUS)0xC000009AL)
#define STATUS_DEVICE_NOT_CONNECTED       ((NTSTATUS)0xC000009DL)
#define STATUS_NOT_SUPPORTED              ((NTSTATUS)0xC00000BBL)
#define STATUS_CANCELLED                  ((NTSTATUS)0xC0000120L)
#define STATUS_IO_DEVICE_ERROR            ((NTSTATUS)0xC0000185L)

#define IRP_MJ_CREATE                     0x00
#define IRP_MJ_CLOSE                      0x02
#define IRP_MJ_INTERNAL_DEVICE_CONTROL    0x0F
#define IRP_MJ_POWER                      0x16
#define IRP_MJ_SYSTEM_CONTROL             0x17
#define IRP_MJ_PNP                        0x1B
#define IRP_MJ_MAXIMUM_FUNCTION           0x1B

#define IRP_MN_START_DEVICE               0x00
#define IRP_MN_QUERY_REMOVE_DEVICE        0x01
#define IRP_MN_REMOVE_DEVICE              0x02
#define IRP_MN_CANCEL_REMOVE_DEVICE       0x03
#define IRP_MN_STOP_DEVICE                0x04
#define IRP_MN_QUERY_STOP_DEVICE          0x05
#define IRP_MN_CANCEL_STOP_DEVICE         0x06
#define IRP_MN_SURPRISE_REMOVAL           0x17

#define SL_PENDING_RETURNED               0x01
#define SL_INVOKE_ON_CANCEL               0x20
#define SL_INVOKE_ON_SUCCESS              0x40
#define SL_INVOKE_ON_ERROR                0x80

#define DO_DEVICE_INITIALIZING            0x00000080U
#define IO_NO_INCREMENT                   0
#define THREAD_ALL_ACCESS                 0x001FFFFFU
#define KernelMode                        0
#define Executive                         0
#define NotificationEvent                 0
#define MmNonCached                       0

#define IOCTL_HID_GET_DEVICE_DESCRIPTOR   0x000B0003U
#define IOCTL_HID_GET_REPORT_DESCRIPTOR   0x000B0007U
#define IOCTL_HID_READ_REPORT             0x000B000BU
#define IOCTL_HID_WRITE_REPORT            0x000B000FU
#define IOCTL_HID_GET_STRING              0x000B0013U
#define IOCTL_HID_ACTIVATE_DEVICE         0x000B001FU
#define IOCTL_HID_DEACTIVATE_DEVICE       0x000B0023U
#define IOCTL_HID_GET_DEVICE_ATTRIBUTES   0x000B0027U
#define IOCTL_HID_SEND_IDLE_NOTIFICATION  0x000B002BU
#define IOCTL_HID_GET_FEATURE             0x000B0192U
#define IOCTL_HID_SET_FEATURE             0x000B0191U

#define HID_STRING_ID_IMANUFACTURER       0x000EU
#define HID_STRING_ID_IPRODUCT            0x000FU
#define HID_STRING_ID_ISERIALNUMBER       0x0010U

#define CmResourceTypeMemory              3

typedef struct _UNICODE_STRING {
    USHORT Length;
    USHORT MaximumLength;
    WCHAR  *Buffer;
} UNICODE_STRING, *PUNICODE_STRING;

typedef struct _IO_STATUS_BLOCK {
    NTSTATUS  Status;
    ULONG     Pad;
    ULONG_PTR Information;
} IO_STATUS_BLOCK, *PIO_STATUS_BLOCK;

typedef struct _KEVENT {
    UINT64 Opaque[8];
} KEVENT, *PKEVENT;

struct _DRIVER_OBJECT;
struct _DEVICE_OBJECT;
struct _IRP;
struct _IO_STACK_LOCATION;

typedef struct _DRIVER_OBJECT *PDRIVER_OBJECT;
typedef struct _DEVICE_OBJECT *PDEVICE_OBJECT;
typedef struct _IRP           *PIRP;
typedef struct _IO_STACK_LOCATION *PIO_STACK_LOCATION;

typedef NTSTATUS (*PDRIVER_DISPATCH)(PDEVICE_OBJECT, PIRP);
typedef NTSTATUS (*PDRIVER_ADD_DEVICE)(PDRIVER_OBJECT, PDEVICE_OBJECT);
typedef VOID     (*PDRIVER_UNLOAD)(PDRIVER_OBJECT);
typedef VOID     (*PDRIVER_CANCEL)(PDEVICE_OBJECT, PIRP);
typedef NTSTATUS (*PIO_COMPLETION_ROUTINE)(PDEVICE_OBJECT, PIRP, PVOID);
typedef VOID     (*PKSTART_ROUTINE)(PVOID);

typedef struct _DRIVER_EXTENSION {
    PDRIVER_OBJECT     DriverObject;
    PDRIVER_ADD_DEVICE AddDevice;
    ULONG              Count;
    ULONG              Pad;
    UNICODE_STRING     ServiceKeyName;
} DRIVER_EXTENSION, *PDRIVER_EXTENSION;

typedef struct _DRIVER_OBJECT {
    UCHAR             Pad0[0x30];
    PDRIVER_EXTENSION DriverExtension;   // +0x30 (verified in hidusb.sys)
    UCHAR             Pad1[0x30];
    PDRIVER_UNLOAD    DriverUnload;      // +0x68 (verified in hidusb.sys)
    PDRIVER_DISPATCH  MajorFunction[28]; // +0x70..+0x148 (verified in hidusb.sys)
} DRIVER_OBJECT;

typedef struct _DEVICE_OBJECT {
    UCHAR Pad0[0x30];
    ULONG Flags;             // +0x30
    ULONG Characteristics;   // +0x34
    PVOID Vpb;               // +0x38
    PVOID DeviceExtension;   // +0x40 (verified in hidusb.sys)
} DEVICE_OBJECT;

typedef struct _HID_DEVICE_EXTENSION {
    PDEVICE_OBJECT PhysicalDeviceObject; // +0x00
    PDEVICE_OBJECT NextDeviceObject;     // +0x08
    PVOID          MiniDeviceExtension;  // +0x10 (verified in hidusb.sys)
} HID_DEVICE_EXTENSION, *PHID_DEVICE_EXTENSION;

typedef struct _HID_MINIDRIVER_REGISTRATION {
    ULONG           Revision;            // +0x00 (must be 1)
    ULONG           Pad0;
    PDRIVER_OBJECT  DriverObject;        // +0x08
    PUNICODE_STRING RegistryPath;        // +0x10
    ULONG           DeviceExtensionSize; // +0x18
    BOOLEAN         DevicesArePolled;    // +0x1C
    UCHAR           Reserved[3];
} HID_MINIDRIVER_REGISTRATION, *PHID_MINIDRIVER_REGISTRATION;

#pragma pack(push, 4)
typedef struct _CM_PARTIAL_RESOURCE_DESCRIPTOR {
    UCHAR  Type;             // +0x00
    UCHAR  ShareDisposition; // +0x01
    USHORT Flags;            // +0x02
    union {
        struct {
            UINT64 Start;    // +0x04
            ULONG  Length;   // +0x0C
        } Memory;
        UCHAR Raw[16];
    } u;
} CM_PARTIAL_RESOURCE_DESCRIPTOR, *PCM_PARTIAL_RESOURCE_DESCRIPTOR;

typedef struct _CM_PARTIAL_RESOURCE_LIST {
    USHORT Version;
    USHORT Revision;
    ULONG  Count;
    CM_PARTIAL_RESOURCE_DESCRIPTOR PartialDescriptors[1];
} CM_PARTIAL_RESOURCE_LIST, *PCM_PARTIAL_RESOURCE_LIST;

typedef struct _CM_FULL_RESOURCE_DESCRIPTOR {
    ULONG InterfaceType;
    ULONG BusNumber;
    CM_PARTIAL_RESOURCE_LIST PartialResourceList;
} CM_FULL_RESOURCE_DESCRIPTOR;

typedef struct _CM_RESOURCE_LIST {
    ULONG Count;
    CM_FULL_RESOURCE_DESCRIPTOR List[1];
} CM_RESOURCE_LIST, *PCM_RESOURCE_LIST;
#pragma pack(pop)

typedef struct _IO_STACK_LOCATION {
    UCHAR MajorFunction; // +0x00
    UCHAR MinorFunction; // +0x01 (verified in hidusb.sys)
    UCHAR Flags;         // +0x02
    UCHAR Control;       // +0x03
    ULONG Pad0;          // +0x04
    union {
        struct {
            ULONG OutputBufferLength; // +0x08
            ULONG PadOut;
            ULONG InputBufferLength;  // +0x10
            ULONG PadIn;
            ULONG IoControlCode;      // +0x18 (verified in hidusb.sys)
            ULONG PadCode;
            PVOID Type3InputBuffer;   // +0x20
        } DeviceIoControl;
        struct {
            PCM_RESOURCE_LIST AllocatedResources;           // +0x08
            PCM_RESOURCE_LIST AllocatedResourcesTranslated; // +0x10
        } StartDevice;
        UINT64 Raw[4]; // +0x08..+0x27
    } Parameters;
    PDEVICE_OBJECT         DeviceObject;      // +0x28
    PVOID                  FileObject;        // +0x30
    PIO_COMPLETION_ROUTINE CompletionRoutine; // +0x38
    PVOID                  Context;           // +0x40
} IO_STACK_LOCATION;

typedef struct _IRP {
    UCHAR           Pad0[0x30];
    IO_STATUS_BLOCK IoStatus;         // +0x30 (Status=+0x30, Info=+0x38)
    CCHAR           RequestorMode;    // +0x40
    BOOLEAN         PendingReturned;  // +0x41
    CHAR            StackCount;       // +0x42
    CHAR            CurrentLocation;  // +0x43
    BOOLEAN         Cancel;           // +0x44
    KIRQL           CancelIrql;       // +0x45
    UCHAR           Pad1[0x22];       // +0x46..+0x67
    PDRIVER_CANCEL  CancelRoutine;    // +0x68
    PVOID           UserBuffer;       // +0x70 (verified in hidusb.sys)
    UCHAR           Pad2[0x40];       // +0x78..+0xB7
    PIO_STACK_LOCATION CurrentStackLocation; // +0xB8 (verified in hidusb.sys)
} IRP;

#pragma pack(push, 1)
typedef struct _HID_DESCRIPTOR {
    UCHAR  bLength;
    UCHAR  bDescriptorType;
    USHORT bcdHID;
    UCHAR  bCountry;
    UCHAR  bNumDescriptors;
    UCHAR  bReportType;
    USHORT wReportLength;
} HID_DESCRIPTOR, *PHID_DESCRIPTOR;
#pragma pack(pop)

typedef struct _HID_DEVICE_ATTRIBUTES {
    ULONG  Size;
    USHORT VendorID;
    USHORT ProductID;
    USHORT VersionNumber;
    USHORT Reserved[11];
} HID_DEVICE_ATTRIBUTES, *PHID_DEVICE_ATTRIBUTES;

typedef struct _HID_XFER_PACKET {
    UCHAR *reportBuffer;
    ULONG  reportBufferLen;
    UCHAR  reportId;
} HID_XFER_PACKET, *PHID_XFER_PACKET;

_Static_assert(offsetof(DRIVER_OBJECT, DriverExtension) == 0x30, "DRIVER_OBJECT.DriverExtension");
_Static_assert(offsetof(DRIVER_OBJECT, DriverUnload) == 0x68, "DRIVER_OBJECT.DriverUnload");
_Static_assert(offsetof(DRIVER_OBJECT, MajorFunction) == 0x70, "DRIVER_OBJECT.MajorFunction");
_Static_assert(offsetof(DEVICE_OBJECT, DeviceExtension) == 0x40, "DEVICE_OBJECT.DeviceExtension");
_Static_assert(offsetof(HID_DEVICE_EXTENSION, MiniDeviceExtension) == 0x10, "HID_DEVICE_EXTENSION.Mini");
_Static_assert(offsetof(HID_MINIDRIVER_REGISTRATION, DevicesArePolled) == 0x1C, "HID_MINIDRIVER_REGISTRATION");
_Static_assert(offsetof(IRP, IoStatus) == 0x30, "IRP.IoStatus");
_Static_assert(offsetof(IRP, CancelRoutine) == 0x68, "IRP.CancelRoutine");
_Static_assert(offsetof(IRP, UserBuffer) == 0x70, "IRP.UserBuffer");
_Static_assert(offsetof(IRP, CurrentStackLocation) == 0xB8, "IRP.CurrentStackLocation");
_Static_assert(sizeof(IO_STACK_LOCATION) == 0x48, "sizeof(IO_STACK_LOCATION)");
_Static_assert(offsetof(IO_STACK_LOCATION, Parameters.DeviceIoControl.IoControlCode) == 0x18, "IoControlCode");
_Static_assert(sizeof(CM_PARTIAL_RESOURCE_DESCRIPTOR) == 20, "sizeof(CM_PARTIAL_RESOURCE_DESCRIPTOR)");
_Static_assert(sizeof(HID_DESCRIPTOR) == 9, "sizeof(HID_DESCRIPTOR)");
_Static_assert(sizeof(HID_DEVICE_ATTRIBUTES) == 32, "sizeof(HID_DEVICE_ATTRIBUTES)");

#ifndef HOST_UNIT_TEST
#define KERNEL_API __declspec(dllimport)
#else
#define KERNEL_API
#endif

KERNEL_API PVOID    MmMapIoSpace(UINT64 PhysicalAddress, SIZE_T NumberOfBytes, ULONG CacheType);
KERNEL_API VOID     MmUnmapIoSpace(PVOID BaseAddress, SIZE_T NumberOfBytes);
KERNEL_API NTSTATUS IofCallDriver(PDEVICE_OBJECT DeviceObject, PIRP Irp);
KERNEL_API VOID     IofCompleteRequest(PIRP Irp, CCHAR PriorityBoost);
KERNEL_API VOID     PoStartNextPowerIrp(PIRP Irp);
KERNEL_API NTSTATUS PoCallDriver(PDEVICE_OBJECT DeviceObject, PIRP Irp);
KERNEL_API VOID     IoAcquireCancelSpinLock(PKIRQL Irql);
KERNEL_API VOID     IoReleaseCancelSpinLock(KIRQL Irql);
KERNEL_API VOID     KeInitializeEvent(PKEVENT Event, ULONG Type, BOOLEAN State);
KERNEL_API LONG     KeSetEvent(PKEVENT Event, LONG Increment, BOOLEAN Wait);
KERNEL_API NTSTATUS KeWaitForSingleObject(PVOID Object, ULONG WaitReason, CCHAR WaitMode, BOOLEAN Alertable, LARGE_INTEGER *Timeout);
KERNEL_API VOID     KeInitializeSpinLock(PKSPIN_LOCK SpinLock);
KERNEL_API KIRQL    KeAcquireSpinLockRaiseToDpc(PKSPIN_LOCK SpinLock);
KERNEL_API VOID     KeReleaseSpinLock(PKSPIN_LOCK SpinLock, KIRQL NewIrql);
KERNEL_API VOID     KeStallExecutionProcessor(ULONG MicroSeconds);
KERNEL_API UINT64   KeQueryUnbiasedInterruptTime(VOID);
KERNEL_API NTSTATUS PsCreateSystemThread(PHANDLE ThreadHandle, ULONG DesiredAccess, PVOID ObjectAttributes, HANDLE ProcessHandle, PVOID ClientId, PKSTART_ROUTINE StartRoutine, PVOID StartContext);
KERNEL_API NTSTATUS PsTerminateSystemThread(NTSTATUS ExitStatus);
KERNEL_API NTSTATUS ObReferenceObjectByHandle(HANDLE Handle, ULONG DesiredAccess, POBJECT_TYPE ObjectType, CCHAR AccessMode, PVOID *Object, PVOID HandleInformation);
KERNEL_API VOID     ObfDereferenceObject(PVOID Object);
KERNEL_API NTSTATUS ZwClose(HANDLE Handle);
KERNEL_API ULONG    DbgPrintEx(ULONG ComponentId, ULONG Level, const char *Format, ...);
KERNEL_API NTSTATUS HidRegisterMinidriver(PHID_MINIDRIVER_REGISTRATION Registration);

static inline PIO_STACK_LOCATION IoGetCurrentIrpStackLocation(PIRP Irp) {
    return Irp->CurrentStackLocation;
}
static inline PIO_STACK_LOCATION IoGetNextIrpStackLocation(PIRP Irp) {
    return Irp->CurrentStackLocation - 1;
}
static inline VOID IoSkipCurrentIrpStackLocation(PIRP Irp) {
    Irp->CurrentLocation++;
    Irp->CurrentStackLocation++;
}
static inline VOID IoCopyCurrentIrpStackLocationToNext(PIRP Irp) {
    const UCHAR *src = (const UCHAR *)IoGetCurrentIrpStackLocation(Irp);
    UCHAR *dst = (UCHAR *)IoGetNextIrpStackLocation(Irp);
    for (ULONG i = 0; i < 0x38U; i++) dst[i] = src[i];
    IoGetNextIrpStackLocation(Irp)->Control = 0;
}
static inline VOID IoSetCompletionRoutine(PIRP Irp, PIO_COMPLETION_ROUTINE Routine, PVOID Context) {
    PIO_STACK_LOCATION nxt = IoGetNextIrpStackLocation(Irp);
    nxt->CompletionRoutine = Routine;
    nxt->Context = Context;
    nxt->Control = SL_INVOKE_ON_SUCCESS | SL_INVOKE_ON_ERROR | SL_INVOKE_ON_CANCEL;
}
static inline VOID IoMarkIrpPending(PIRP Irp) {
    IoGetCurrentIrpStackLocation(Irp)->Control |= SL_PENDING_RETURNED;
}

#endif
