// SPDX-License-Identifier: MIT
// FT3518 report format verified against the Mi A3 downstream kernel.
#ifndef LAUREL_REPORT_H
#define LAUREL_REPORT_H
#include <stddef.h>
#include <stdint.h>

#define LAUREL_TOUCH_CONTACTS 10u
#define LAUREL_TOUCH_REPORT_BYTES (3u + 6u * LAUREL_TOUCH_CONTACTS)
#define LAUREL_TOUCH_MAX_X 720u
#define LAUREL_TOUCH_MAX_Y 1560u

typedef struct {
    uint16_t x, y;
    uint8_t present, pressure, area;
} LAUREL_CONTACT;

typedef struct {
    LAUREL_CONTACT contact[LAUREL_TOUCH_CONTACTS]; // Indexed by hardware ID.
    uint16_t seen_ids;
    uint8_t reported_count, active_count;
} LAUREL_TOUCH_FRAME;

typedef enum {
    LAUREL_REPORT_OK = 0,
    LAUREL_REPORT_SHORT,
    LAUREL_REPORT_INVALID
} LAUREL_REPORT_STATUS;

// No partial output on failure. Caller must preserve its previous HID state.
LAUREL_REPORT_STATUS LaurelParseReport(const uint8_t *report, size_t length,
                                      LAUREL_TOUCH_FRAME *frame);
#endif
