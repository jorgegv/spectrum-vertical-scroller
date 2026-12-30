#ifndef _BUILD_H
#define _BUILD_H

#include "jsp.h"

// Memory map (ZX):
// $8000 - $E5FF: code/data/bss
// $E600 - $E700: IM2 vector table
// $E701 - $E7E6: stack
// $E7E7 - $E7E9: jump to ISR
// $E840 - $FFFF: JSP data

// Memory map (CPC):
// $0038 - $003A: jump to ISR
// $1200 - ...  : code/data/bss
// ...          : stack, just below JSP data
// ...   - $BFFF: JSP data (start depends on the mode)
// $C000 - $FFFF: screen

// The stack address and the rest of CRT options are set in the Makefile: when
// linking objects, zcc ignores the #pragma output lines in the sources

#include <stdio.h>
#include <conio.h>
#include <intrinsic.h>

#include "config.h"
#include "perf.h"
#include "offscreen.h"
#include "screen.h"
#include "tile.h"
#include "graphics.h"
#include "scroll_map.h"
#include "kbd.h"
#include "debug.h"

#endif // _BUILD_H
