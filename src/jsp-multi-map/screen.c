#include "build.h"

#ifdef JSP_TARGET_CPC

#if defined( CPC_MODE2 ) || defined( CPC_MODE2_FAST )
#define CPC_SCREEN_MODE		2
#define CONSOLE_WIDTH		80
#elif defined( CPC_MODE0 ) || defined( CPC_MODE0_FAST ) || defined( CPC_MODE0_IMASK )
#define CPC_SCREEN_MODE		0
#define CONSOLE_WIDTH		20
#else
#define CPC_SCREEN_MODE		1
#define CONSOLE_WIDTH		40
#endif

// set screen mode and palette, and disable both ROMs.  The firmware can't be
// used after this, so z88dk's console is also configured here by hand
void init_cpc_video( void ) __naked {
__asm
	EXTERN	__cpc_mode
	EXTERN	__cpc_ink0
	EXTERN	__cpc_ink1
	EXTERN	__console_w

	ld bc,0x7f00
	ld hl,palette
	ld e,3
palette_loop:
	ld a,(hl)
	out (c),a			;; select pen
	inc hl
	ld a,(hl)
	out (c),a			;; set its ink
	inc hl
	dec e
	jr nz,palette_loop

	ld a,0x8c + CPC_SCREEN_MODE	;; ROMs off + mode
	out (c),a

	ld a,CPC_SCREEN_MODE
	ld (__cpc_mode),a
	ld a,CONSOLE_WIDTH
	ld (__console_w),a
	ld a,0x80			;; text in pen 1, in Modes 0 and 1
	ld (__cpc_ink0),a
	ld (__cpc_ink1),a
	ret

palette:
	defb 0x00, 0x43			;; pen 0: pastel yellow
	defb 0x01, 0x54			;; pen 1: black
	defb 0x10, 0x4b			;; border: bright white
__endasm;
}

#endif // JSP_TARGET_CPC

struct jsp_rect full_screen = {
    .row = 0,
    .col = 0,
    .width = JSP_GRID_COLS,
    .height = JSP_GRID_ROWS,
};

void init_tile_map( void ) {
    uint8_t r,c;

    // initialize JSP
    jsp_init( 0, DEFAULT_ATTR );

    // set default background and paper for all screen
    jsp_invalidate_rect( &full_screen );
    jsp_redraw();

    // setup the JSP tile map to point to the cells in the offscreen buffer
    // the top rows are reserved for drawing and not visible
    // the tile array is configured in columns!
    for ( c = 0; c < SCROLL_AREA_WIDTH_BYTES; c++ )
      for ( r = 0; r < SCROLL_AREA_HEIGHT; r++ )
        jsp_tile_put( SCROLL_AREA_TOP + r, SCROLL_AREA_GRID_LEFT + c,          // screen position
          SCROLL_AREA_ATTR,
          ( uint16_t ) offscreen_cell_address( SCROLL_MAP_TILE_HEIGHT + r, SCROLL_MAP_TILE_WIDTH_BYTES + c ) );       // pointer
}

// the hidden bands point to their cells in the offscreen when visible, and to
// the blank tile when not
void set_hidden_tile_band( uint8_t visible ) {
    uint8_t r,c;
    for ( c = 0; c < SCROLL_AREA_EXTENDED_WIDTH_BYTES; c++ )
      for ( r = 0; r < SCROLL_AREA_EXTENDED_HEIGHT; r++ ) {
        // skip the visible scroll area
        if ( r >= SCROLL_MAP_TILE_HEIGHT && r < SCROLL_MAP_TILE_HEIGHT + SCROLL_AREA_HEIGHT &&
             c >= SCROLL_MAP_TILE_WIDTH_BYTES && c < SCROLL_MAP_TILE_WIDTH_BYTES + SCROLL_AREA_WIDTH_BYTES )
            continue;
        jsp_tile_put( SCROLL_AREA_EXTENDED_TOP + r, SCROLL_AREA_EXTENDED_GRID_LEFT + c,          // screen position
          visible ? HIDDEN_BAND_VISIBLE_ATTR : DEFAULT_ATTR,
          visible ? ( uint16_t ) offscreen_cell_address( r, c ) : ' ' );       // pointer
      }
}

struct jsp_rect scroll_area_debug = {
    .row	= SCROLL_AREA_EXTENDED_TOP,
    .col	= SCROLL_AREA_EXTENDED_GRID_LEFT,
    .width	= SCROLL_AREA_EXTENDED_WIDTH_BYTES,
    .height	= SCROLL_AREA_EXTENDED_HEIGHT,
};

struct jsp_rect scroll_area_nodebug = {
    .row	= SCROLL_AREA_TOP,
    .col	= SCROLL_AREA_GRID_LEFT,
    .width	= SCROLL_AREA_WIDTH_BYTES,
    .height	= SCROLL_AREA_HEIGHT,
};

struct jsp_rect *scroll_area_p = &scroll_area_nodebug;

void redraw_scroll_area( void ) {
    jsp_invalidate_rect( scroll_area_p );
    jsp_redraw();
}

void enable_hidden_band_view( void ) {
    set_hidden_tile_band( 1 );
    scroll_area_p = &scroll_area_debug;
    redraw_scroll_area();
}

void disable_hidden_band_view( void ) {
    set_hidden_tile_band( 0 );
    redraw_scroll_area();
    scroll_area_p = &scroll_area_nodebug;
}

void init_screen( void ) {
#ifdef JSP_TARGET_CPC
    init_cpc_video();
#endif
    init_tile_map();

    if ( debug_enabled )
        enable_hidden_band_view();
    else
        disable_hidden_band_view();
}
