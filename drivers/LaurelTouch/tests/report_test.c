// SPDX-License-Identifier: MIT
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "laurel_report.h"

static void empty(uint8_t *p) { memset(p, 0xff, LAUREL_TOUCH_REPORT_BYTES); p[0]=p[1]=p[2]=0; }
static void point(uint8_t *p, unsigned slot, unsigned id, unsigned event, unsigned x, unsigned y) {
    p += 3+6*slot;
    p[0]=(uint8_t)((event<<6)|(x>>8)); p[1]=(uint8_t)x;
    p[2]=(uint8_t)((id<<4)|(y>>8)); p[3]=(uint8_t)y; p[4]=0x80; p[5]=0xa0;
}
static void bad(uint8_t *p, size_t n) {
    LAUREL_TOUCH_FRAME f, saved;
    memset(&f, 0x5a, sizeof(f)); saved=f;
    assert(LaurelParseReport(p,n,&f)!=LAUREL_REPORT_OK);
    assert(memcmp(&f,&saved,sizeof(f))==0);
}
int main(void) {
    uint8_t p[LAUREL_TOUCH_REPORT_BYTES];
    LAUREL_TOUCH_FRAME f;
    unsigned i, j; uint32_t random=0x61253518;
    empty(p); p[2]=1; point(p,0,9,0,720,1560);
    assert(LaurelParseReport(p,sizeof(p),&f)==LAUREL_REPORT_OK);
    assert(f.active_count==1 && f.contact[9].present && !f.contact[0].present);
    assert(f.contact[9].x==720 && f.contact[9].y==1560 && f.contact[9].area==10);
    p[2]=0; point(p,0,9,1,4095,4095); // Explicit UP with zero active count.
    assert(LaurelParseReport(p,sizeof(p),&f)==LAUREL_REPORT_OK && f.active_count==0);
    empty(p); p[2]=2; point(p,0,7,2,100,200); point(p,1,3,0,400,900);
    assert(LaurelParseReport(p,sizeof(p),&f)==LAUREL_REPORT_OK);
    assert(f.contact[7].present && f.contact[3].present && !f.contact[1].present);
    point(p,1,7,2,400,900); bad(p,sizeof(p)); // Duplicate hardware ID.
    empty(p); p[2]=10;
    for(i=0;i<10;i++) point(p,i,9-i,2,10*i,100*i);
    assert(LaurelParseReport(p,sizeof(p),&f)==LAUREL_REPORT_OK && f.active_count==10);
    for(i=0;i<sizeof(p);i++) bad(p,i); // Every truncation boundary.
    p[2]=11; bad(p,sizeof(p));
    empty(p); p[2]=1; point(p,0,10,0,1,2); bad(p,sizeof(p));
    point(p,0,0,3,1,2); bad(p,sizeof(p));
    point(p,0,0,0,721,2); bad(p,sizeof(p));
    point(p,0,0,0,1,1561); bad(p,sizeof(p));
    point(p,0,0,0,1,2); p[2]=0; bad(p,sizeof(p));
    p[2]=1; p[0]=0x40; bad(p,sizeof(p)); // Factory mode.
    memset(p,0xff,sizeof(p)); bad(p,sizeof(p));
    empty(p); bad(p,sizeof(p)); // A sentinel-only packet is not a release report.
    assert(LaurelParseReport(NULL,63,&f)==LAUREL_REPORT_INVALID);
    assert(LaurelParseReport(p,63,NULL)==LAUREL_REPORT_INVALID);
    // Deterministic malformed-input coverage with output/canary invariants.
    for(i=0;i<200000;i++) {
        struct { uint64_t before; LAUREL_TOUCH_FRAME frame; uint64_t after; } out;
        for(j=0;j<sizeof(p);j++) {random=random*1664525u+1013904223u;p[j]=(uint8_t)(random>>24);}
        out.before=out.after=UINT64_C(0x123456789abcdef0);
        memset(&out.frame,0x5a,sizeof(out.frame)); f=out.frame;
        if(LaurelParseReport(p,i%65,&out.frame)==LAUREL_REPORT_OK) {
            assert(out.frame.reported_count<=10 && out.frame.active_count<=10);
            for(j=0;j<10;j++) if(out.frame.contact[j].present)
                assert(out.frame.contact[j].x<=720 && out.frame.contact[j].y<=1560);
        } else assert(memcmp(&out.frame,&f,sizeof(f))==0);
        assert(out.before==UINT64_C(0x123456789abcdef0) && out.after==out.before);
    }
    puts("FT3518 REPORT PASS: IDs, ten contacts, releases, bounds, truncation, 200000 mutations");
    return 0;
}
