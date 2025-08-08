
#include "platform/platform.h"
#include "tonegen/tonegen.h"
#include "dtmf/dtmf.h"
#include "ringer/ringer.h"
#include "linecard/linecard.h"
#include "trunk/trunk.h"
#include "utils/os.h"
#include "fft.h"
#include <stdint.h>
#include <stdio.h>
#include <inttypes.h>


int main()
{
    platform_boot();

    tonegen_init();
    dtmf_init();
    ringer_init();
    linecard_init();
    trunk_init();

    fprintf(stderr, "--- tinytelco V2.0.0 ---\r\n");

    tonegen_set_tone(&tone_generators[0], TONE_DIAL);
    tonegen_set_tone(&tone_generators[1], TONE_OFF_HOOK);
    tonegen_set_tone(&tone_generators[2], TONE_REORDER);

    // ringer_start_ring(&ringers[0]);
    // ringer_start_ring(&ringers[7]);
    // ringer_start_ring(&ringers[6]);

    platform_start_wdt();

    vTaskStartScheduler();
    while (1);
}


