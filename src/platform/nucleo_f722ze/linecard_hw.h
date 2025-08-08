#pragma once

#define N_LINE_CARDS 8


struct linecard_hw {
    GPIO_TypeDef *hook_port;
    uint32_t hook_pin;
};
