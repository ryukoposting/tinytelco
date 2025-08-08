// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025 Evan Perry Grove
#pragma once

#include "utils/macros.h"


#define VERSION_MAJOR       2
#define VERSION_MINOR       0
#define VERSION_PATCH       0

#if defined(XMC4700_RELAX)
#define PLATFORM_STRING         "xmc4700_relax"
#define VENDOR_STRING           "infineon"
#elif defined(NUCLEO_F722ZE)
#define PLATFORM_STRING         "nucleo_f722ze"
#define VENDOR_STRING           "st"
#else
#error Missing definitions for PLATFORM and VENDOR
#endif

#ifdef NDEBUG
#define BUILD_STRING            "release"
#else
#define BUILD_STRING            "debug"
#endif

#define VERSION_STRING\
    STRINGIFY(VERSION_MAJOR) "." \
    STRINGIFY(VERSION_MINOR) "." \
    STRINGIFY(VERSION_PATCH)


char const *info_license_string();
