#ifndef _SCREEN_H
#define _SCREEN_H

void init_screen( void );
void redraw_scroll_area( void );
void enable_hidden_band_view( void );
void disable_hidden_band_view( void );

// colours: only used on the ZX, the CPC has no attributes
#ifdef JSP_TARGET_ZX
#include <spectrum.h>
#define DEFAULT_ATTR			( PAPER_WHITE | INK_BLACK )
#define HIDDEN_BAND_VISIBLE_ATTR	( PAPER_WHITE | INK_BLACK | BRIGHT )
#define SCROLL_AREA_ATTR		( PAPER_YELLOW | INK_BLACK )
#else
#define DEFAULT_ATTR			0
#define HIDDEN_BAND_VISIBLE_ATTR	0
#define SCROLL_AREA_ATTR		0
#endif

// text positions: the ZX console has 64 columns; on the CPC 80, 40 or 20.  In
// Mode 0 there is only room for text above and below the scroll area
#ifdef JSP_TARGET_ZX
#define PANEL_COL	52
#define FPS_COL		40
#elif PIXELS_PER_BYTE == 2
#define PANEL_COL	0
#define FPS_COL		5
#else
#define PANEL_COL	27
#define FPS_COL		12
#endif
#define FPS_ROW		23

#endif // _SCREEN_H
