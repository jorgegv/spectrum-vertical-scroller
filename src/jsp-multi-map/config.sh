#!/bin/bash

# This script generates the config.h file with macros #defined as raw
# numbers (i.e.  not with calculations _and_ maybe parentheses). 
# Parentheses are interpreted by the assembler as "content at address XXX"
# and generate incorrect code when used in inline asm e.g.  for instruction
# "ld de,VARIABLE", if VARIABLE is defined as "(TOP + 23)"

# TARGET (from the Makefile): zx, or cpc<mode> with one of JSP's CPC modes

#############################################
## Configuration variables
#############################################

# Scroll area dimensions and position, in char cells (8x8 pixels)
SCROLL_AREA_TOP=4
SCROLL_AREA_WIDTH=16
SCROLL_AREA_HEIGHT=16

case "$TARGET" in
	# the Mode 0 screen is only 20 cells wide: the area and its hidden bands fill it
	cpc0*)	SCROLL_AREA_LEFT=2 ;;
	*)	SCROLL_AREA_LEFT=8 ;;
esac

# The visible scroll area has a surrounding invisible area for drawing
# tiles just before they should come into view.  This area is one tile wide
# in all directions.  The SCROLL_AREA_EXTENDED_...  macros below take this into
# account.

SCROLL_MAP_TILE_WIDTH=2
SCROLL_MAP_TILE_HEIGHT=2

# the file which includes the scroll map - found in dir maps/
# dimensions are automatically calculated from it
SCROLL_MAP_FILE=walls.scrollmap

#############################################
## End of configuration variables
#############################################

# Pixels per byte of the offscreen buffer and the tiles.  Mode 1 MONO keeps
# them in 1bpp, JSP expands them when it draws.
case "$TARGET" in
	zx|cpc2*|cpc1_mono)	PIXELS_PER_BYTE=8 ;;
	cpc1*)			PIXELS_PER_BYTE=4 ;;
	cpc0*)			PIXELS_PER_BYTE=2 ;;
	*)			echo "Unknown TARGET '$TARGET'" >&2; exit 1 ;;
esac
