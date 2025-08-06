
#include "platform/platform.h"
#include "tonegen/tonegen.h"
#include "dtmf/dtmf.h"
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

    fprintf(stderr, "--- TelcoFW V2.0.0 ---\r\n");

    tonegen_set_tone(&tone_generators[0], TONE_DIAL);
    tonegen_set_tone(&tone_generators[1], TONE_OFF_HOOK);
    tonegen_set_tone(&tone_generators[2], TONE_REORDER);

    platform_start_wdt();

    vTaskStartScheduler();
    while (1);
}


