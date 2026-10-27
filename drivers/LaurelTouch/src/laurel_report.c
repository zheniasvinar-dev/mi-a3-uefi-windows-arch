// SPDX-License-Identifier: MIT
#include "laurel_report.h"

LAUREL_REPORT_STATUS LaurelParseReport(const uint8_t *report, size_t length,
                                      LAUREL_TOUCH_FRAME *frame)
{
    LAUREL_TOUCH_FRAME parsed = {0};
    unsigned int i;
    if (report == NULL || frame == NULL) return LAUREL_REPORT_INVALID;
    if (length < LAUREL_TOUCH_REPORT_BYTES) return LAUREL_REPORT_SHORT;
    // Device mode bits 6:4 must describe normal operation, not factory test.
    if ((report[0] & 0x70u) != 0) return LAUREL_REPORT_INVALID;
    parsed.reported_count = report[2] & 0x0fu;
    if (parsed.reported_count > LAUREL_TOUCH_CONTACTS) return LAUREL_REPORT_INVALID;
    // TD_STATUS counts active touches, while records can also contain UPs.
    // Scan all ten record positions until the invalid-ID sentinel, as Linux
    // does; iterating only TD_STATUS would lose the last finger's release.
    for (i = 0; i < LAUREL_TOUCH_CONTACTS; ++i) {
        const uint8_t *p = report + 3u + i * 6u;
        unsigned int id = p[2] >> 4;
        unsigned int event = p[0] >> 6;
        LAUREL_CONTACT *contact;
        if (id == 0x0fu) break;
        if (id >= LAUREL_TOUCH_CONTACTS || event == 3u ||
            (parsed.seen_ids & (1u << id)) != 0) return LAUREL_REPORT_INVALID;
        parsed.seen_ids |= (uint16_t)(1u << id);
        contact = &parsed.contact[id];
        contact->x = (uint16_t)(((p[0] & 0x0fu) << 8) | p[1]);
        contact->y = (uint16_t)(((p[2] & 0x0fu) << 8) | p[3]);
        contact->pressure = p[4];
        contact->area = p[5] >> 4;
        if (event == 0u || event == 2u) {
            if (parsed.reported_count == 0 || contact->x > LAUREL_TOUCH_MAX_X ||
                contact->y > LAUREL_TOUCH_MAX_Y) return LAUREL_REPORT_INVALID;
            contact->present = 1;
            ++parsed.active_count;
        }
        // UP coordinates can be stale. They are not emitted as active points.
    }
    if (parsed.seen_ids == 0 || parsed.active_count > parsed.reported_count)
        return LAUREL_REPORT_INVALID;
    *frame = parsed;
    return LAUREL_REPORT_OK;
}
