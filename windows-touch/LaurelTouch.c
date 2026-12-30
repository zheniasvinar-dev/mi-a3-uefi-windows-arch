// SPDX-License-Identifier: GPL-2.0-only
// Native ARM64 Windows 10 HID Multi-Touch Minidriver for Xiaomi Mi A3 (SM6125)
// Talks directly to QUPv3 GENI I2C2 (0x04A88000, pre-clocked & powered by
// LaurelTouchDxe in UEFI) and FocalTech FT3518 (I2C 0x38, 720x1560).
#include "win_wdm_arm64.h"

#define GENI_EXPECTED_BASE       0x04A88000ULL
#define GENI_MIN_LENGTH          0x00001000U

#define GENI_FORCE_DEFAULT_REG   0x020U
#define GENI_OUTPUT_CTRL         0x024U
#define SE_GENI_CGC_CTRL         0x028U
#define SE_GENI_STATUS           0x040U
#define GENI_SER_M_CLK_CFG       0x048U
#define GENI_IF_DISABLE_RO       0x064U
#define GENI_FW_REVISION_RO      0x068U
#define SE_GENI_CLK_SEL          0x07CU
#define SE_GENI_BYTE_GRAN        0x254U
#define SE_GENI_DMA_MODE_EN      0x258U
#define SE_GENI_TX_PACKING_CFG0  0x260U
#define SE_GENI_TX_PACKING_CFG1  0x264U
#define SE_I2C_TX_TRANS_LEN      0x26CU
#define SE_I2C_RX_TRANS_LEN      0x270U
#define SE_I2C_SCL_COUNTERS      0x278U
#define SE_GENI_RX_PACKING_CFG0  0x284U
#define SE_GENI_RX_PACKING_CFG1  0x288U
#define SE_GENI_M_CMD0           0x600U
#define SE_GENI_M_CMD_CTRL_REG   0x604U
#define SE_GENI_M_IRQ_STATUS     0x610U
#define SE_GENI_M_IRQ_EN         0x614U
#define SE_GENI_M_IRQ_CLEAR      0x618U
#define SE_GENI_S_IRQ_CLEAR      0x648U
#define SE_GENI_TX_FIFO0         0x700U
#define SE_GENI_RX_FIFO0         0x780U
#define SE_GENI_RX_FIFO_STATUS   0x804U
#define SE_GENI_TX_WATERMARK_REG 0x80CU
#define SE_GENI_RX_WATERMARK_REG 0x810U
#define SE_GENI_RX_RFR_WM_REG    0x814U
#define SE_DMA_TX_IRQ_CLR        0xC44U
#define SE_DMA_RX_IRQ_CLR        0xD44U
#define SE_GSI_EVENT_EN          0xE18U
#define SE_IRQ_EN                0xE1CU
#define SE_DMA_GENERAL_CFG       0xE30U

#define GENI_SE_I2C              3U
#define M_GENI_CMD_ACTIVE        (1U << 0)
#define M_GENI_CMD_ABORT         (1U << 1)
#define M_GENI_CMD_CANCEL        (1U << 2)
#define M_CMD_DONE_EN            (1U << 0)
#define M_CMD_OVERRUN_EN         (1U << 1)
#define M_ILLEGAL_CMD_EN         (1U << 2)
#define M_CMD_FAILURE_EN         (1U << 3)
#define M_CMD_CANCEL_EN          (1U << 4)
#define M_CMD_ABORT_EN           (1U << 5)
#define M_GP_IRQ_1_EN            (1U << 10)
#define M_GP_IRQ_3_EN            (1U << 12)
#define M_GP_IRQ_4_EN            (1U << 13)
#define SE_I2C_ERR_MASK          (M_CMD_OVERRUN_EN | M_ILLEGAL_CMD_EN | M_CMD_FAILURE_EN | \
                                  M_GP_IRQ_1_EN | M_GP_IRQ_3_EN | M_GP_IRQ_4_EN)
#define SE_I2C_POLL_IRQ_MASK     (M_CMD_DONE_EN | M_CMD_CANCEL_EN | M_CMD_ABORT_EN | SE_I2C_ERR_MASK)

#define I2C_WRITE_OP             (1U << 27)
#define I2C_READ_OP              (2U << 27)
#define I2C_STOP_STRETCH         (1U << 2)
#define I2C_SLV_ADDR(Addr)       (((UINT32)(Addr) & 0x7FU) << 9)

// 19.2 MHz XO -> 100 kHz Standard Mode (matches hardware-verified LaurelTouchDxe)
#define GENI_I2C_100K_CLK_CFG    ((7U << 4) | 1U)
#define GENI_I2C_100K_SCL_CNT    ((10U << 20) | (12U << 10) | 26U)
#define GENI_PACKING_CFG0        0x0007F8FEU
#define GENI_PACKING_CFG1        0x000FFEFEU

#define FT_I2C_ADDR              0x38U
#define FT_REG_TD_STATUS         0x02U
#define FT_REG_CHIP_ID           0xA3U
#define FT_MAX_CONTACTS          5U
#define FT_MAX_X                 720U
#define FT_MAX_Y                 1560U
#define FT_RAW_FRAME_LEN         (1U + FT_MAX_CONTACTS * 6U) // 31 bytes

#define REPORT_ID_TOUCH          1U
#define REPORT_ID_MAX_CONTACTS   2U
#define MAX_PENDING_IRPS         16U

#pragma pack(push, 1)
typedef struct _HID_TOUCH_CONTACT {
    UINT8  Flags; // bit0=TipSwitch, bit1=InRange
    UINT8  ContactId;
    UINT16 X;
    UINT16 Y;
} HID_TOUCH_CONTACT;

typedef struct _HID_TOUCH_INPUT_REPORT {
    UINT8             ReportId;
    HID_TOUCH_CONTACT Contacts[FT_MAX_CONTACTS];
    UINT16            ScanTime;
    UINT8             ContactCount;
} HID_TOUCH_INPUT_REPORT;
#pragma pack(pop)

_Static_assert(sizeof(HID_TOUCH_CONTACT) == 6, "HID_TOUCH_CONTACT size");
_Static_assert(sizeof(HID_TOUCH_INPUT_REPORT) == 34, "HID_TOUCH_INPUT_REPORT size");

// Helper macro for one 6-byte Finger collection in HID Report Descriptor:
// 1B (TipSwitch + InRange + 6b pad), 1B ContactId, 2B X (0..720), 2B Y (0..1560)
#define FINGER_COLLECTION \
    0x05, 0x0D,             /* Usage Page (Digitizers) */ \
    0x09, 0x22,             /* Usage (Finger) */ \
    0xA1, 0x02,             /* Collection (Logical) */ \
    0x09, 0x42,             /*   Usage (Tip Switch) */ \
    0x09, 0x32,             /*   Usage (In Range) */ \
    0x15, 0x00,             /*   Logical Minimum (0) */ \
    0x25, 0x01,             /*   Logical Maximum (1) */ \
    0x75, 0x01,             /*   Report Size (1) */ \
    0x95, 0x02,             /*   Report Count (2) */ \
    0x81, 0x02,             /*   Input (Data, Var, Abs) */ \
    0x75, 0x06,             /*   Report Size (6) */ \
    0x95, 0x01,             /*   Report Count (1) */ \
    0x81, 0x03,             /*   Input (Const, Var, Abs) */ \
    0x09, 0x51,             /*   Usage (Contact Identifier) */ \
    0x75, 0x08,             /*   Report Size (8) */ \
    0x95, 0x01,             /*   Report Count (1) */ \
    0x15, 0x00,             /*   Logical Minimum (0) */ \
    0x25, 0x0F,             /*   Logical Maximum (15) */ \
    0x81, 0x02,             /*   Input (Data, Var, Abs) */ \
    0x05, 0x01,             /*   Usage Page (Generic Desktop) */ \
    0x75, 0x10,             /*   Report Size (16) */ \
    0x95, 0x01,             /*   Report Count (1) */ \
    0x55, 0x0E,             /*   Unit Exponent (-2: 0.01 cm = 0.1 mm) */ \
    0x65, 0x11,             /*   Unit (SI Lin: cm) */ \
    0x09, 0x30,             /*   Usage (X) */ \
    0x15, 0x00,             /*   Logical Minimum (0) */ \
    0x26, 0xD0, 0x02,       /*   Logical Maximum (720) */ \
    0x35, 0x00,             /*   Physical Minimum (0) */ \
    0x46, 0x94, 0x02,       /*   Physical Maximum (660 = 66.0 mm) */ \
    0x81, 0x02,             /*   Input (Data, Var, Abs) */ \
    0x09, 0x31,             /*   Usage (Y) */ \
    0x15, 0x00,             /*   Logical Minimum (0) */ \
    0x26, 0x18, 0x06,       /*   Logical Maximum (1560) */ \
    0x35, 0x00,             /*   Physical Minimum (0) */ \
    0x46, 0x96, 0x05,       /*   Physical Maximum (1430 = 143.0 mm) */ \
    0x81, 0x02,             /*   Input (Data, Var, Abs) */ \
    0x35, 0x00,             /*   Physical Minimum (0) -> reset to logical */ \
    0x45, 0x00,             /*   Physical Maximum (0) -> reset to logical */ \
    0x55, 0x00,             /*   Unit Exponent (0) */ \
    0x65, 0x00,             /*   Unit (None) */ \
    0xC0                    /* End Collection */

static const UCHAR gReportDescriptor[] = {
    0x05, 0x0D,             // Usage Page (Digitizers)
    0x09, 0x04,             // Usage (Touch Screen)
    0xA1, 0x01,             // Collection (Application)
    0x85, REPORT_ID_TOUCH,  //   Report ID (1)
    FINGER_COLLECTION,
    FINGER_COLLECTION,
    FINGER_COLLECTION,
    FINGER_COLLECTION,
    FINGER_COLLECTION,
    0x05, 0x0D,             //   Usage Page (Digitizers)
    0x09, 0x56,             //   Usage (Scan Time)
    0x55, 0x0C,             //   Unit Exponent (-4: 100 us)
    0x66, 0x01, 0x10,       //   Unit (SI Lin: Seconds)
    0x15, 0x00,             //   Logical Minimum (0)
    0x27, 0xFF, 0xFF, 0x00, 0x00, // Logical Maximum (65535)
    0x75, 0x10,             //   Report Size (16)
    0x95, 0x01,             //   Report Count (1)
    0x81, 0x02,             //   Input (Data, Var, Abs)
    0x55, 0x00,             //   Unit Exponent (0)
    0x65, 0x00,             //   Unit (None)
    0x09, 0x54,             //   Usage (Contact Count)
    0x15, 0x00,             //   Logical Minimum (0)
    0x25, FT_MAX_CONTACTS,  //   Logical Maximum (5)
    0x75, 0x08,             //   Report Size (8)
    0x95, 0x01,             //   Report Count (1)
    0x81, 0x02,             //   Input (Data, Var, Abs)
    0x85, REPORT_ID_MAX_CONTACTS, // Report ID (2)
    0x09, 0x55,             //   Usage (Contact Count Maximum)
    0x15, 0x00,             //   Logical Minimum (0)
    0x25, FT_MAX_CONTACTS,  //   Logical Maximum (5)
    0x75, 0x08,             //   Report Size (8)
    0x95, 0x01,             //   Report Count (1)
    0xB1, 0x02,             //   Feature (Data, Var, Abs)
    0xC0                    // End Collection
};

typedef struct _TOUCH_TRACK_SLOT {
    BOOLEAN Active;
    UINT8   ContactId;
    UINT16  X;
    UINT16  Y;
} TOUCH_TRACK_SLOT;

typedef struct _LAUREL_TOUCH_EXT {
    volatile UINT32 *GeniBase;
    SIZE_T           GeniLength;
    KEVENT           StopEvent;
    KEVENT           ThreadExited;
    PVOID            ThreadObj;
    BOOLEAN          ThreadSpawned;
    volatile LONG    Stopping;
    volatile BOOLEAN HardwareReady;
    PIRP             PendingIrps[MAX_PENDING_IRPS];
    ULONG            PendingCount;
    TOUCH_TRACK_SLOT PrevSlots[FT_MAX_CONTACTS];
    UINT8            PrevCount;
    UINT8            EmptyDebounce;
    UINT8            ConsecutiveErrs;
} LAUREL_TOUCH_EXT, *PLAUREL_TOUCH_EXT;

static void CopyBytes(void *dst, const void *src, SIZE_T n) {
    UCHAR *d = (UCHAR *)dst;
    const UCHAR *s = (const UCHAR *)src;
    for (SIZE_T i = 0; i < n; i++) d[i] = s[i];
}

static void ZeroBytes(void *dst, SIZE_T n) {
    UCHAR *d = (UCHAR *)dst;
    for (SIZE_T i = 0; i < n; i++) d[i] = 0;
}

#ifndef HOST_UNIT_TEST
void *memset(void *s, int c, size_t n) {
    UCHAR *p = (UCHAR *)s;
    for (size_t i = 0; i < n; i++) p[i] = (UCHAR)c;
    return s;
}
void *memcpy(void *dst, const void *src, size_t n) {
    CopyBytes(dst, src, n);
    return dst;
}
#endif

static inline UINT32 GeniRead32(PLAUREL_TOUCH_EXT Ext, UINT32 Offset) {
    return Ext->GeniBase[Offset >> 2];
}

static inline VOID GeniWrite32(PLAUREL_TOUCH_EXT Ext, UINT32 Offset, UINT32 Val) {
    Ext->GeniBase[Offset >> 2] = Val;
#ifndef HOST_UNIT_TEST
    __asm__ volatile("dsb sy" ::: "memory");
#endif
}

static VOID GeniDrainRxFifo(PLAUREL_TOUCH_EXT Ext) {
    for (UINT32 i = 0; i < 64U && (GeniRead32(Ext, SE_GENI_RX_FIFO_STATUS) & 0x01FFFFFFU) != 0; i++) {
        (void)GeniRead32(Ext, SE_GENI_RX_FIFO0);
    }
}

static VOID GeniCancelAbort(PLAUREL_TOUCH_EXT Ext) {
    UINT32 i;
    GeniWrite32(Ext, SE_GENI_M_IRQ_CLEAR, 0xFFFFFFFFU);
    GeniWrite32(Ext, SE_GENI_M_CMD_CTRL_REG, M_GENI_CMD_CANCEL);
    for (i = 0; i < 500U; i++) {
        if ((GeniRead32(Ext, SE_GENI_M_IRQ_STATUS) & M_CMD_CANCEL_EN) != 0) break;
        KeStallExecutionProcessor(10);
    }
    if (i == 500U) {
        GeniWrite32(Ext, SE_GENI_M_CMD_CTRL_REG, M_GENI_CMD_ABORT);
        for (i = 0; i < 500U; i++) {
            if ((GeniRead32(Ext, SE_GENI_M_IRQ_STATUS) & M_CMD_ABORT_EN) != 0) break;
            KeStallExecutionProcessor(10);
        }
    }
    GeniWrite32(Ext, SE_GENI_TX_WATERMARK_REG, 0);
    GeniDrainRxFifo(Ext);
    GeniWrite32(Ext, SE_GENI_M_IRQ_CLEAR, 0xFFFFFFFFU);
}

static VOID GeniQuiesce(PLAUREL_TOUCH_EXT Ext) {
    if (Ext->GeniBase == NULL) return;
    if ((GeniRead32(Ext, SE_GENI_STATUS) & M_GENI_CMD_ACTIVE) != 0) GeniCancelAbort(Ext);
    GeniDrainRxFifo(Ext);
    GeniWrite32(Ext, SE_GENI_M_IRQ_EN, 0U);
    GeniWrite32(Ext, SE_GENI_M_IRQ_CLEAR, 0xFFFFFFFFU);
}

static NTSTATUS GeniInitI2c(PLAUREL_TOUCH_EXT Ext) {
    UINT32 fwRev = GeniRead32(Ext, GENI_FW_REVISION_RO);
    UINT32 proto = (fwRev >> 8) & 0xFFU;
    if (fwRev == 0xFFFFFFFFU || proto != GENI_SE_I2C) return STATUS_NO_SUCH_DEVICE;
    if ((GeniRead32(Ext, GENI_IF_DISABLE_RO) & 1U) != 0) return STATUS_NO_SUCH_DEVICE;
    if ((GeniRead32(Ext, SE_GENI_STATUS) & M_GENI_CMD_ACTIVE) != 0) GeniCancelAbort(Ext);
    GeniDrainRxFifo(Ext);

    GeniWrite32(Ext, SE_GSI_EVENT_EN, 0);
    GeniWrite32(Ext, SE_GENI_M_IRQ_CLEAR, 0xFFFFFFFFU);
    GeniWrite32(Ext, SE_GENI_S_IRQ_CLEAR, 0xFFFFFFFFU);
    GeniWrite32(Ext, SE_DMA_TX_IRQ_CLR, 0xFFFFFFFFU);
    GeniWrite32(Ext, SE_DMA_RX_IRQ_CLR, 0xFFFFFFFFU);

    GeniWrite32(Ext, SE_GENI_CGC_CTRL, GeniRead32(Ext, SE_GENI_CGC_CTRL) | 0x7FU);
    GeniWrite32(Ext, SE_DMA_GENERAL_CFG, GeniRead32(Ext, SE_DMA_GENERAL_CFG) | 0x0FU);
    GeniWrite32(Ext, GENI_OUTPUT_CTRL, 0x7FU);
    GeniWrite32(Ext, GENI_FORCE_DEFAULT_REG, 1U);

    GeniWrite32(Ext, SE_IRQ_EN, GeniRead32(Ext, SE_IRQ_EN) | 0x0FU);
    GeniWrite32(Ext, SE_GENI_DMA_MODE_EN, GeniRead32(Ext, SE_GENI_DMA_MODE_EN) & ~1U);
    GeniWrite32(Ext, SE_GENI_RX_WATERMARK_REG, 1U);
    GeniWrite32(Ext, SE_GENI_RX_RFR_WM_REG, 4U);

    GeniWrite32(Ext, SE_GENI_TX_PACKING_CFG0, GENI_PACKING_CFG0);
    GeniWrite32(Ext, SE_GENI_TX_PACKING_CFG1, GENI_PACKING_CFG1);
    GeniWrite32(Ext, SE_GENI_RX_PACKING_CFG0, GENI_PACKING_CFG0);
    GeniWrite32(Ext, SE_GENI_RX_PACKING_CFG1, GENI_PACKING_CFG1);
    GeniWrite32(Ext, SE_GENI_BYTE_GRAN, 0U);

    GeniWrite32(Ext, SE_GENI_CLK_SEL, 0U);
    GeniWrite32(Ext, GENI_SER_M_CLK_CFG, GENI_I2C_100K_CLK_CFG);
    GeniWrite32(Ext, SE_I2C_SCL_COUNTERS, GENI_I2C_100K_SCL_CNT);
    GeniWrite32(Ext, SE_GENI_M_IRQ_EN, SE_I2C_POLL_IRQ_MASK);
    return STATUS_SUCCESS;
}

static NTSTATUS GeniI2cReadReg(PLAUREL_TOUCH_EXT Ext, UINT8 SlaveAddr, UINT8 Reg, UINT8 *Buf, UINT32 Len) {
    UINT32 i, rd = 0;
    if (Buf == NULL || Len == 0 || Len > 64U) return STATUS_INVALID_PARAMETER;
    if ((GeniRead32(Ext, SE_GENI_STATUS) & M_GENI_CMD_ACTIVE) != 0) GeniCancelAbort(Ext);

    // Phase 1: write 1-byte register address with STOP_STRETCH (repeated start)
    GeniWrite32(Ext, SE_GENI_M_IRQ_CLEAR, 0xFFFFFFFFU);
    GeniWrite32(Ext, SE_I2C_TX_TRANS_LEN, 1U);
    GeniWrite32(Ext, SE_GENI_M_CMD0, I2C_WRITE_OP | I2C_SLV_ADDR(SlaveAddr) | I2C_STOP_STRETCH);
    GeniWrite32(Ext, SE_GENI_TX_FIFO0, (UINT32)Reg);

    for (i = 0; i < 1000U; i++) {
        UINT32 st = GeniRead32(Ext, SE_GENI_M_IRQ_STATUS);
        if ((st & SE_I2C_ERR_MASK) != 0) {
            GeniCancelAbort(Ext);
            return STATUS_IO_DEVICE_ERROR;
        }
        if ((st & M_CMD_DONE_EN) != 0) {
            GeniWrite32(Ext, SE_GENI_M_IRQ_CLEAR, st);
            break;
        }
        KeStallExecutionProcessor(10);
    }
    if (i == 1000U) {
        GeniCancelAbort(Ext);
        return STATUS_TIMEOUT;
    }

    // Phase 2: read Len bytes with STOP
    GeniWrite32(Ext, SE_GENI_M_IRQ_CLEAR, 0xFFFFFFFFU);
    GeniWrite32(Ext, SE_I2C_RX_TRANS_LEN, Len);
    GeniWrite32(Ext, SE_GENI_M_CMD0, I2C_READ_OP | I2C_SLV_ADDR(SlaveAddr));

    for (i = 0; i < 2000U; i++) {
        UINT32 st = GeniRead32(Ext, SE_GENI_M_IRQ_STATUS);
        if ((st & SE_I2C_ERR_MASK) != 0) {
            GeniCancelAbort(Ext);
            return STATUS_IO_DEVICE_ERROR;
        }
        UINT32 rxWc = GeniRead32(Ext, SE_GENI_RX_FIFO_STATUS) & 0x01FFFFFFU;
        while (rxWc > 0 && rd < Len) {
            UINT32 w = GeniRead32(Ext, SE_GENI_RX_FIFO0);
            for (UINT32 b = 0; b < 4U && rd < Len; b++) {
                Buf[rd++] = (UINT8)(w & 0xFFU);
                w >>= 8;
            }
            rxWc--;
        }
        if ((st & M_CMD_DONE_EN) != 0) {
            rxWc = GeniRead32(Ext, SE_GENI_RX_FIFO_STATUS) & 0x01FFFFFFU;
            while (rxWc > 0 && rd < Len) {
                UINT32 w = GeniRead32(Ext, SE_GENI_RX_FIFO0);
                for (UINT32 b = 0; b < 4U && rd < Len; b++) {
                    Buf[rd++] = (UINT8)(w & 0xFFU);
                    w >>= 8;
                }
                rxWc--;
            }
            GeniWrite32(Ext, SE_GENI_M_IRQ_CLEAR, st);
            return (rd == Len) ? STATUS_SUCCESS : STATUS_IO_DEVICE_ERROR;
        }
        KeStallExecutionProcessor(10);
    }
    GeniCancelAbort(Ext);
    return STATUS_TIMEOUT;
}

// Convert a raw 31-byte FT3518 register dump (0x02..0x20) into a Windows 10
// HID Multi-Touch Input Report (Report ID 1, 34 bytes).
// Returns TRUE if a report should be emitted (active touch or clean lift).
static BOOLEAN BuildTouchReport(
    PLAUREL_TOUCH_EXT Ext,
    const UINT8 *Raw,
    UINT16 ScanTime100Us,
    HID_TOUCH_INPUT_REPORT *Out)
{
    TOUCH_TRACK_SLOT cur[FT_MAX_CONTACTS];
    UINT8 curCount = 0;
    UINT8 tdCount = Raw[0] & 0x0FU;

    ZeroBytes(cur, sizeof(cur));
    if (tdCount > 10U) tdCount = 0; // guard against bus noise (0xFF)
    UINT8 scanSlots = tdCount < FT_MAX_CONTACTS ? tdCount : FT_MAX_CONTACTS;

    for (UINT8 i = 0; i < scanSlots; i++) {
        const UINT8 *p = &Raw[1U + (UINT32)i * 6U];
        UINT8 ev = (p[0] >> 6) & 0x03U; // 0=PressDown, 1=LiftUp, 2=Contact
        UINT8 id = (p[2] >> 4) & 0x0FU;
        UINT16 x = (UINT16)(((UINT32)(p[0] & 0x0FU) << 8) | p[1]);
        UINT16 y = (UINT16)(((UINT32)(p[2] & 0x0FU) << 8) | p[3]);
        if ((ev == 0U || ev == 2U) && x <= FT_MAX_X && y <= FT_MAX_Y) {
            // Avoid duplicate ContactIds in the same frame
            BOOLEAN dup = FALSE;
            for (UINT8 k = 0; k < curCount; k++) {
                if (cur[k].ContactId == id) { dup = TRUE; break; }
            }
            if (!dup && curCount < FT_MAX_CONTACTS) {
                cur[curCount].Active = TRUE;
                cur[curCount].ContactId = id;
                cur[curCount].X = x;
                cur[curCount].Y = y;
                curCount++;
            }
        }
    }

    // Debounce single-sample empty glitches while fingers are down (1 frame = 10ms)
    if (curCount == 0 && Ext->PrevCount > 0 && Ext->EmptyDebounce < 1U) {
        Ext->EmptyDebounce++;
        return FALSE;
    }
    Ext->EmptyDebounce = 0;

    if (curCount == 0 && Ext->PrevCount == 0) {
        return FALSE; // completely idle
    }

    ZeroBytes(Out, sizeof(*Out));
    Out->ReportId = REPORT_ID_TOUCH;
    Out->ScanTime = ScanTime100Us;

    UINT8 outIdx = 0;
    // 1) Emit all currently active contacts (TipSwitch=1, InRange=1)
    for (UINT8 i = 0; i < curCount && outIdx < FT_MAX_CONTACTS; i++) {
        Out->Contacts[outIdx].Flags = 0x03U;
        Out->Contacts[outIdx].ContactId = cur[i].ContactId;
        Out->Contacts[outIdx].X = cur[i].X;
        Out->Contacts[outIdx].Y = cur[i].Y;
        outIdx++;
    }
    // 2) Emit clean Lift-Up (TipSwitch=0, InRange=0) for any previously active
    //    ContactId that disappeared this frame (required by Windows touch stack).
    for (UINT8 j = 0; j < Ext->PrevCount && outIdx < FT_MAX_CONTACTS; j++) {
        BOOLEAN stillDown = FALSE;
        for (UINT8 i = 0; i < curCount; i++) {
            if (cur[i].ContactId == Ext->PrevSlots[j].ContactId) {
                stillDown = TRUE;
                break;
            }
        }
        if (!stillDown) {
            Out->Contacts[outIdx].Flags = 0x00U;
            Out->Contacts[outIdx].ContactId = Ext->PrevSlots[j].ContactId;
            Out->Contacts[outIdx].X = Ext->PrevSlots[j].X;
            Out->Contacts[outIdx].Y = Ext->PrevSlots[j].Y;
            outIdx++;
        }
    }

    Out->ContactCount = outIdx;
    CopyBytes(Ext->PrevSlots, cur, sizeof(cur));
    Ext->PrevCount = curCount;
    return (outIdx > 0);
}

static inline PLAUREL_TOUCH_EXT GetExt(PDEVICE_OBJECT DevObj) {
    PHID_DEVICE_EXTENSION hidExt = (PHID_DEVICE_EXTENSION)DevObj->DeviceExtension;
    return (PLAUREL_TOUCH_EXT)hidExt->MiniDeviceExtension;
}

static VOID LaurelCancelReadIrp(PDEVICE_OBJECT DevObj, PIRP Irp) {
    PLAUREL_TOUCH_EXT ext = GetExt(DevObj);
    for (ULONG i = 0; i < ext->PendingCount; i++) {
        if (ext->PendingIrps[i] == Irp) {
            for (ULONG j = i + 1; j < ext->PendingCount; j++) {
                ext->PendingIrps[j - 1] = ext->PendingIrps[j];
            }
            ext->PendingCount--;
            ext->PendingIrps[ext->PendingCount] = NULL;
            break;
        }
    }
    IoReleaseCancelSpinLock(Irp->CancelIrql);
    Irp->IoStatus.Status = STATUS_CANCELLED;
    Irp->IoStatus.Information = 0;
    IofCompleteRequest(Irp, IO_NO_INCREMENT);
}

static VOID CancelAllPendingReads(PLAUREL_TOUCH_EXT Ext) {
    PIRP toCancel[MAX_PENDING_IRPS];
    ULONG count = 0;
    KIRQL irql = 0;

    IoAcquireCancelSpinLock(&irql);
    while (Ext->PendingCount > 0) {
        PIRP irp = Ext->PendingIrps[0];
        for (ULONG j = 1; j < Ext->PendingCount; j++) {
            Ext->PendingIrps[j - 1] = Ext->PendingIrps[j];
        }
        Ext->PendingCount--;
        Ext->PendingIrps[Ext->PendingCount] = NULL;
        if (irp != NULL) {
            irp->CancelRoutine = NULL;
            toCancel[count++] = irp;
        }
    }
    IoReleaseCancelSpinLock(irql);

    for (ULONG i = 0; i < count; i++) {
        toCancel[i]->IoStatus.Status = STATUS_CANCELLED;
        toCancel[i]->IoStatus.Information = 0;
        IofCompleteRequest(toCancel[i], IO_NO_INCREMENT);
    }
}

static VOID CompleteOnePendingRead(PLAUREL_TOUCH_EXT Ext, const HID_TOUCH_INPUT_REPORT *Report) {
    PIRP irp = NULL;
    KIRQL irql = 0;

    IoAcquireCancelSpinLock(&irql);
    while (Ext->PendingCount > 0) {
        PIRP cand = Ext->PendingIrps[0];
        for (ULONG j = 1; j < Ext->PendingCount; j++) {
            Ext->PendingIrps[j - 1] = Ext->PendingIrps[j];
        }
        Ext->PendingCount--;
        Ext->PendingIrps[Ext->PendingCount] = NULL;
        if (cand != NULL && !cand->Cancel) {
            cand->CancelRoutine = NULL;
            irp = cand;
            break;
        }
    }
    IoReleaseCancelSpinLock(irql);

    if (irp != NULL) {
        PIO_STACK_LOCATION sp = IoGetCurrentIrpStackLocation(irp);
        if (irp->UserBuffer != NULL && sp->Parameters.DeviceIoControl.OutputBufferLength >= sizeof(*Report)) {
            CopyBytes(irp->UserBuffer, Report, sizeof(*Report));
            irp->IoStatus.Status = STATUS_SUCCESS;
            irp->IoStatus.Information = sizeof(*Report);
        } else {
            irp->IoStatus.Status = STATUS_BUFFER_TOO_SMALL;
            irp->IoStatus.Information = 0;
        }
        IofCompleteRequest(irp, IO_NO_INCREMENT);
    }
}

static VOID LaurelTouchPollThread(PVOID Context) {
    PDEVICE_OBJECT devObj = (PDEVICE_OBJECT)Context;
    PLAUREL_TOUCH_EXT ext = GetExt(devObj);
    UINT8 raw[FT_RAW_FRAME_LEN];
    HID_TOUCH_INPUT_REPORT report;
    LARGE_INTEGER delay10ms = -100000LL; // 10 ms relative (100 Hz)

    while (!ext->Stopping) {
        NTSTATUS waitSt = KeWaitForSingleObject(&ext->StopEvent, Executive, KernelMode, FALSE, &delay10ms);
        if (waitSt == STATUS_SUCCESS || ext->Stopping) break;
        if (!ext->HardwareReady || ext->GeniBase == NULL) continue;

        // Fast-path idle poll: when no fingers were down, read just 1 byte (TD_STATUS)
        // to avoid burning 3ms of 100kHz I2C bus time every 10ms while idle.
        NTSTATUS st;
        if (ext->PrevCount == 0) {
            UINT8 td = 0;
            st = GeniI2cReadReg(ext, FT_I2C_ADDR, FT_REG_TD_STATUS, &td, 1U);
            if (!NT_SUCCESS(st)) {
                ext->ConsecutiveErrs++;
                if (ext->ConsecutiveErrs >= 20U) {
                    (void)GeniInitI2c(ext);
                    ext->ConsecutiveErrs = 0;
                }
                continue;
            }
            ext->ConsecutiveErrs = 0;
            if ((td & 0x0FU) == 0U || (td & 0x0FU) > 10U) continue;
        }

        st = GeniI2cReadReg(ext, FT_I2C_ADDR, FT_REG_TD_STATUS, raw, sizeof(raw));
        if (!NT_SUCCESS(st)) {
            ext->ConsecutiveErrs++;
            if (ext->ConsecutiveErrs >= 20U) {
                (void)GeniInitI2c(ext);
                ext->ConsecutiveErrs = 0;
            }
            continue;
        }
        ext->ConsecutiveErrs = 0;

        UINT16 scanTime = (UINT16)((KeQueryUnbiasedInterruptTime() / 1000ULL) & 0xFFFFULL);
        if (BuildTouchReport(ext, raw, scanTime, &report)) {
            CompleteOnePendingRead(ext, &report);
        }
    }

    KeSetEvent(&ext->ThreadExited, 0, FALSE);
    PsTerminateSystemThread(STATUS_SUCCESS);
}

static VOID StopHardwareAndThread(PLAUREL_TOUCH_EXT Ext) {
    Ext->Stopping = 1;
    Ext->HardwareReady = FALSE;
    KeSetEvent(&Ext->StopEvent, 0, FALSE);
    if (Ext->ThreadObj != NULL) {
        (void)KeWaitForSingleObject(Ext->ThreadObj, Executive, KernelMode, FALSE, NULL);
        ObfDereferenceObject(Ext->ThreadObj);
        Ext->ThreadObj = NULL;
        Ext->ThreadSpawned = FALSE;
    } else if (Ext->ThreadSpawned) {
        // Fallback if ObReferenceObjectByHandle failed after PsCreateSystemThread succeeded:
        // wait on ThreadExited before unmapping MMIO or allowing MiniDeviceExtension free.
        (void)KeWaitForSingleObject(&Ext->ThreadExited, Executive, KernelMode, FALSE, NULL);
        Ext->ThreadSpawned = FALSE;
    }
    CancelAllPendingReads(Ext);
    if (Ext->GeniBase != NULL) {
        GeniQuiesce(Ext);
        MmUnmapIoSpace((PVOID)Ext->GeniBase, Ext->GeniLength);
        Ext->GeniBase = NULL;
        Ext->GeniLength = 0;
    }
}

static NTSTATUS StartDeviceCompletion(PDEVICE_OBJECT DevObj, PIRP Irp, PVOID Context) {
    (void)DevObj; (void)Irp;
    KeSetEvent((PKEVENT)Context, 0, FALSE);
    return STATUS_MORE_PROCESSING_REQUIRED;
}

static NTSTATUS LaurelStartDevice(PDEVICE_OBJECT DevObj, PIRP Irp) {
    PHID_DEVICE_EXTENSION hidExt = (PHID_DEVICE_EXTENSION)DevObj->DeviceExtension;
    PLAUREL_TOUCH_EXT ext = (PLAUREL_TOUCH_EXT)hidExt->MiniDeviceExtension;
    PIO_STACK_LOCATION sp = IoGetCurrentIrpStackLocation(Irp);
    KEVENT doneEvent;
    NTSTATUS status;

    KeInitializeEvent(&doneEvent, NotificationEvent, FALSE);
    IoCopyCurrentIrpStackLocationToNext(Irp);
    IoSetCompletionRoutine(Irp, StartDeviceCompletion, &doneEvent);
    status = IofCallDriver(hidExt->NextDeviceObject, Irp);
    if (status == STATUS_PENDING) {
        (void)KeWaitForSingleObject(&doneEvent, Executive, KernelMode, FALSE, NULL);
        status = Irp->IoStatus.Status;
    }
    if (!NT_SUCCESS(status)) {
        IofCompleteRequest(Irp, IO_NO_INCREMENT);
        return status;
    }

    // Parse ACPI translated memory resource (must be QUPv3 GENI I2C2 @ 0x04A88000)
    UINT64 physAddr = 0;
    ULONG physLen = 0;
    PCM_RESOURCE_LIST resList = sp->Parameters.StartDevice.AllocatedResourcesTranslated;
    if (resList != NULL && resList->Count > 0) {
        PCM_PARTIAL_RESOURCE_LIST plist = &resList->List[0].PartialResourceList;
        for (ULONG i = 0; i < plist->Count; i++) {
            PCM_PARTIAL_RESOURCE_DESCRIPTOR d = &plist->PartialDescriptors[i];
            if (d->Type == CmResourceTypeMemory && d->u.Memory.Length >= GENI_MIN_LENGTH) {
                physAddr = d->u.Memory.Start;
                physLen = d->u.Memory.Length;
                break;
            }
        }
    }

    if (physAddr != GENI_EXPECTED_BASE || physLen < GENI_MIN_LENGTH || physLen > 0x10000U) {
        status = STATUS_INSUFFICIENT_RESOURCES;
        goto Out;
    }

    StopHardwareAndThread(ext);
    ext->Stopping = 0;
    ext->HardwareReady = FALSE;
    ext->ThreadSpawned = FALSE;
    KeInitializeEvent(&ext->StopEvent, NotificationEvent, FALSE);
    KeInitializeEvent(&ext->ThreadExited, NotificationEvent, FALSE);
    ZeroBytes(ext->PrevSlots, sizeof(ext->PrevSlots));
    ext->PrevCount = 0;
    ext->EmptyDebounce = 0;
    ext->ConsecutiveErrs = 0;

    ext->GeniBase = (volatile UINT32 *)MmMapIoSpace(physAddr, physLen, MmNonCached);
    if (ext->GeniBase == NULL) {
        status = STATUS_INSUFFICIENT_RESOURCES;
        goto Out;
    }
    ext->GeniLength = physLen;

    status = GeniInitI2c(ext);
    if (!NT_SUCCESS(status)) {
        StopHardwareAndThread(ext);
        goto Out;
    }

    // Verify FT3518 responds on I2C 0x38
    UINT8 chipId = 0;
    for (ULONG tries = 0; tries < 3U; tries++) {
        status = GeniI2cReadReg(ext, FT_I2C_ADDR, FT_REG_CHIP_ID, &chipId, 1U);
        if (NT_SUCCESS(status) && chipId != 0x00U && chipId != 0xFFU) break;
        KeStallExecutionProcessor(5000);
    }
    if (!NT_SUCCESS(status) || chipId == 0x00U || chipId == 0xFFU) {
        status = STATUS_DEVICE_NOT_CONNECTED;
        StopHardwareAndThread(ext);
        goto Out;
    }

    HANDLE thHandle = NULL;
    status = PsCreateSystemThread(&thHandle, THREAD_ALL_ACCESS, NULL, NULL, NULL, LaurelTouchPollThread, DevObj);
    if (!NT_SUCCESS(status)) {
        StopHardwareAndThread(ext);
        goto Out;
    }
    ext->ThreadSpawned = TRUE;
    status = ObReferenceObjectByHandle(thHandle, THREAD_ALL_ACCESS, NULL, KernelMode, &ext->ThreadObj, NULL);
    (void)ZwClose(thHandle);
    if (!NT_SUCCESS(status)) {
        ext->ThreadObj = NULL;
        StopHardwareAndThread(ext);
        goto Out;
    }
    ext->HardwareReady = TRUE;
    status = STATUS_SUCCESS;

Out:
    Irp->IoStatus.Status = status;
    Irp->IoStatus.Information = 0;
    IofCompleteRequest(Irp, IO_NO_INCREMENT);
    return status;
}

static NTSTATUS LaurelPnp(PDEVICE_OBJECT DevObj, PIRP Irp) {
    PHID_DEVICE_EXTENSION hidExt = (PHID_DEVICE_EXTENSION)DevObj->DeviceExtension;
    PLAUREL_TOUCH_EXT ext = (PLAUREL_TOUCH_EXT)hidExt->MiniDeviceExtension;
    PIO_STACK_LOCATION sp = IoGetCurrentIrpStackLocation(Irp);

    switch (sp->MinorFunction) {
    case IRP_MN_START_DEVICE:
        return LaurelStartDevice(DevObj, Irp);
    case IRP_MN_STOP_DEVICE:
    case IRP_MN_SURPRISE_REMOVAL:
    case IRP_MN_REMOVE_DEVICE:
        StopHardwareAndThread(ext);
        Irp->IoStatus.Status = STATUS_SUCCESS;
        IoSkipCurrentIrpStackLocation(Irp);
        return IofCallDriver(hidExt->NextDeviceObject, Irp);
    case IRP_MN_QUERY_STOP_DEVICE:
    case IRP_MN_QUERY_REMOVE_DEVICE:
    case IRP_MN_CANCEL_STOP_DEVICE:
    case IRP_MN_CANCEL_REMOVE_DEVICE:
        Irp->IoStatus.Status = STATUS_SUCCESS;
        IoSkipCurrentIrpStackLocation(Irp);
        return IofCallDriver(hidExt->NextDeviceObject, Irp);
    default:
        IoSkipCurrentIrpStackLocation(Irp);
        return IofCallDriver(hidExt->NextDeviceObject, Irp);
    }
}

static NTSTATUS LaurelPower(PDEVICE_OBJECT DevObj, PIRP Irp) {
    PHID_DEVICE_EXTENSION hidExt = (PHID_DEVICE_EXTENSION)DevObj->DeviceExtension;
    PoStartNextPowerIrp(Irp);
    IoSkipCurrentIrpStackLocation(Irp);
    return PoCallDriver(hidExt->NextDeviceObject, Irp);
}

static NTSTATUS LaurelSystemControl(PDEVICE_OBJECT DevObj, PIRP Irp) {
    PHID_DEVICE_EXTENSION hidExt = (PHID_DEVICE_EXTENSION)DevObj->DeviceExtension;
    IoSkipCurrentIrpStackLocation(Irp);
    return IofCallDriver(hidExt->NextDeviceObject, Irp);
}

static NTSTATUS HandleGetString(PIRP Irp, PIO_STACK_LOCATION Sp) {
    static const WCHAR sMfg[]  = u"Xiaomi";
    static const WCHAR sProd[] = u"Mi A3 FT3518 Touchscreen";
    static const WCHAR sSer[]  = u"MIA3-FT3518";
    ULONG strId = (ULONG)((ULONG_PTR)Sp->Parameters.DeviceIoControl.Type3InputBuffer & 0xFFFFU);
    const WCHAR *src = NULL;
    SIZE_T bytes = 0;

    if (strId == HID_STRING_ID_IMANUFACTURER)      { src = sMfg;  bytes = sizeof(sMfg); }
    else if (strId == HID_STRING_ID_IPRODUCT)      { src = sProd; bytes = sizeof(sProd); }
    else if (strId == HID_STRING_ID_ISERIALNUMBER) { src = sSer;  bytes = sizeof(sSer); }
    else return STATUS_INVALID_PARAMETER;

    if (Irp->UserBuffer == NULL || Sp->Parameters.DeviceIoControl.OutputBufferLength < bytes) {
        return STATUS_BUFFER_TOO_SMALL;
    }
    CopyBytes(Irp->UserBuffer, src, bytes);
    Irp->IoStatus.Information = bytes;
    return STATUS_SUCCESS;
}

static NTSTATUS LaurelInternalIoctl(PDEVICE_OBJECT DevObj, PIRP Irp) {
    PLAUREL_TOUCH_EXT ext = GetExt(DevObj);
    PIO_STACK_LOCATION sp = IoGetCurrentIrpStackLocation(Irp);
    ULONG code = sp->Parameters.DeviceIoControl.IoControlCode;
    ULONG outLen = sp->Parameters.DeviceIoControl.OutputBufferLength;
    NTSTATUS status = STATUS_NOT_SUPPORTED;
    Irp->IoStatus.Information = 0;

    switch (code) {
    case IOCTL_HID_GET_DEVICE_DESCRIPTOR:
        if (Irp->UserBuffer == NULL || outLen < sizeof(HID_DESCRIPTOR)) {
            status = STATUS_BUFFER_TOO_SMALL;
        } else {
            HID_DESCRIPTOR desc;
            desc.bLength = sizeof(HID_DESCRIPTOR);
            desc.bDescriptorType = 0x21U;
            desc.bcdHID = 0x0111U;
            desc.bCountry = 0U;
            desc.bNumDescriptors = 1U;
            desc.bReportType = 0x22U;
            desc.wReportLength = (USHORT)sizeof(gReportDescriptor);
            CopyBytes(Irp->UserBuffer, &desc, sizeof(desc));
            Irp->IoStatus.Information = sizeof(desc);
            status = STATUS_SUCCESS;
        }
        break;

    case IOCTL_HID_GET_REPORT_DESCRIPTOR:
        if (Irp->UserBuffer == NULL || outLen < sizeof(gReportDescriptor)) {
            status = STATUS_BUFFER_TOO_SMALL;
        } else {
            CopyBytes(Irp->UserBuffer, gReportDescriptor, sizeof(gReportDescriptor));
            Irp->IoStatus.Information = sizeof(gReportDescriptor);
            status = STATUS_SUCCESS;
        }
        break;

    case IOCTL_HID_GET_DEVICE_ATTRIBUTES:
        if (Irp->UserBuffer == NULL || outLen < sizeof(HID_DEVICE_ATTRIBUTES)) {
            status = STATUS_BUFFER_TOO_SMALL;
        } else {
            HID_DEVICE_ATTRIBUTES attr;
            ZeroBytes(&attr, sizeof(attr));
            attr.Size = sizeof(HID_DEVICE_ATTRIBUTES);
            attr.VendorID = 0x2808U;  // FocalTech
            attr.ProductID = 0x3518U; // FT3518
            attr.VersionNumber = 0x0100U;
            CopyBytes(Irp->UserBuffer, &attr, sizeof(attr));
            Irp->IoStatus.Information = sizeof(attr);
            status = STATUS_SUCCESS;
        }
        break;

    case IOCTL_HID_GET_FEATURE: {
        PHID_XFER_PACKET pkt = (PHID_XFER_PACKET)Irp->UserBuffer;
        if (pkt != NULL && pkt->reportId == REPORT_ID_MAX_CONTACTS &&
            pkt->reportBuffer != NULL && pkt->reportBufferLen >= 2U) {
            pkt->reportBuffer[0] = REPORT_ID_MAX_CONTACTS;
            pkt->reportBuffer[1] = FT_MAX_CONTACTS;
            Irp->IoStatus.Information = 2U;
            status = STATUS_SUCCESS;
        } else {
            status = STATUS_INVALID_PARAMETER;
        }
        break;
    }

    case IOCTL_HID_READ_REPORT: {
        if (Irp->UserBuffer == NULL || outLen < sizeof(HID_TOUCH_INPUT_REPORT)) {
            status = STATUS_BUFFER_TOO_SMALL;
            break;
        }
        KIRQL irql = 0;
        IoAcquireCancelSpinLock(&irql);
        if (ext->Stopping || Irp->Cancel) {
            IoReleaseCancelSpinLock(irql);
            status = STATUS_CANCELLED;
            break;
        }
        if (ext->PendingCount >= MAX_PENDING_IRPS) {
            IoReleaseCancelSpinLock(irql);
            status = STATUS_INSUFFICIENT_RESOURCES;
            break;
        }
        IoMarkIrpPending(Irp);
        Irp->CancelRoutine = LaurelCancelReadIrp;
        ext->PendingIrps[ext->PendingCount++] = Irp;
        IoReleaseCancelSpinLock(irql);
        return STATUS_PENDING;
    }

    case IOCTL_HID_GET_STRING:
        status = HandleGetString(Irp, sp);
        break;

    case IOCTL_HID_ACTIVATE_DEVICE:
    case IOCTL_HID_DEACTIVATE_DEVICE:
        status = STATUS_SUCCESS;
        break;

    default:
        status = STATUS_NOT_SUPPORTED;
        break;
    }

    Irp->IoStatus.Status = status;
    IofCompleteRequest(Irp, IO_NO_INCREMENT);
    return status;
}

static NTSTATUS LaurelAddDevice(PDRIVER_OBJECT DriverObj, PDEVICE_OBJECT DevObj) {
    (void)DriverObj;
    PLAUREL_TOUCH_EXT ext = GetExt(DevObj);
    ZeroBytes(ext, sizeof(*ext));
    KeInitializeEvent(&ext->StopEvent, NotificationEvent, FALSE);
    KeInitializeEvent(&ext->ThreadExited, NotificationEvent, FALSE);
    DevObj->Flags &= ~DO_DEVICE_INITIALIZING;
    return STATUS_SUCCESS;
}

static VOID LaurelUnload(PDRIVER_OBJECT DriverObj) {
    (void)DriverObj;
}

NTSTATUS DriverEntry(PDRIVER_OBJECT DriverObject, PUNICODE_STRING RegistryPath);

// Force lld-link to emit a real .reloc (IMAGE_REL_BASED_DIR64) section.
// Pure PC-relative ARM64 code otherwise has 0 relocations, causing lld-link
// to omit the Base Relocation Table and Windows MmLoadSystemImage to reject
// the driver with 0xC000026C (STATUS_DRIVER_UNABLE_TO_LOAD).
void (*const g_RelocAnchor[2])(void) = {
    (void (*)(void))&DriverEntry,
    (void (*)(void))&LaurelAddDevice,
};

NTSTATUS DriverEntry(PDRIVER_OBJECT DriverObject, PUNICODE_STRING RegistryPath) {
    HID_MINIDRIVER_REGISTRATION reg;
    void (*const volatile *anchor)(void) = g_RelocAnchor;
    (void)anchor[0];
    ZeroBytes(&reg, sizeof(reg));

    DriverObject->MajorFunction[IRP_MJ_INTERNAL_DEVICE_CONTROL] = LaurelInternalIoctl;
    DriverObject->MajorFunction[IRP_MJ_PNP]                     = LaurelPnp;
    DriverObject->MajorFunction[IRP_MJ_POWER]                   = LaurelPower;
    DriverObject->MajorFunction[IRP_MJ_SYSTEM_CONTROL]          = LaurelSystemControl;
    DriverObject->DriverExtension->AddDevice                    = LaurelAddDevice;
    DriverObject->DriverUnload                                  = LaurelUnload;

    reg.Revision            = 1U;
    reg.DriverObject        = DriverObject;
    reg.RegistryPath        = RegistryPath;
    reg.DeviceExtensionSize = sizeof(LAUREL_TOUCH_EXT);
    reg.DevicesArePolled    = FALSE;

    return HidRegisterMinidriver(&reg);
}
