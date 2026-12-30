#include <stdint.h>
#include <stdlib.h>

#include "build.h"

#ifndef WALK

///////////////////////////////////////////////////////////////////////////
// Interactive program: move the viewport with QAOP, toggle the debug panel
// and the hidden bands with D, change the scroll step with S
///////////////////////////////////////////////////////////////////////////

uint8_t scroll_step = 1;
uint8_t kbd_state = 0;

#if PIXELS_PER_BYTE == 2

void update_status_panel( void ) {
    gotoxy( PANEL_COL, 0 ); printf( "X:%-3d Y:%-3d", scroll_map.viewport_pos.x, scroll_map.viewport_pos.y );
    gotoxy( PANEL_COL, 1 ); printf( "STEP:%dpx KBD:0x%02X", scroll_step, kbd_state );
}

void clear_status_panel( void ) {
    gotoxy( PANEL_COL, 0 ); printf( "             " );
    gotoxy( PANEL_COL, 1 ); printf( "                   " );
}

#else

void update_status_panel( void ) {
    gotoxy( PANEL_COL, 2 ); puts( "VIEWPORT:" );
    gotoxy( PANEL_COL, 3 ); printf( "   X: %-3d", scroll_map.viewport_pos.x);
    gotoxy( PANEL_COL, 4 ); printf( "   Y: %-3d", scroll_map.viewport_pos.y );
    gotoxy( PANEL_COL, 6 ); printf( "STEP: %dpx ", scroll_step );
    gotoxy( PANEL_COL, 8 ); printf( " KBD: 0x%02X", kbd_state );
}

void clear_status_panel( void ) {
    uint8_t i;
    for (i=2; i <= 8; i++ ) {
        gotoxy( PANEL_COL, i ); puts("            ");
    }
}

#endif

void run( void ) {
    static uint8_t dir;

    if ( debug_enabled )
        update_status_panel();

    reset_perfmeter();
    while (1) {
        // read kbd and scroll according to QAOP
        kbd_state = kbd_read();

        // check debug toggle
        if ( kbd_state & KBD_IN_DEBUG ) {
            debug_enabled = ! debug_enabled;
            if ( debug_enabled ) {
                enable_hidden_band_view();
                update_status_panel();
            } else {
                disable_hidden_band_view();
                clear_status_panel();
            }
            msleep( 100 );
        }

        // check speed toggle
        if ( kbd_state & KBD_IN_SPEED ) {
            scroll_step *= 2;
            if ( scroll_step > 8 )
                scroll_step = 1;
            update_status_panel();
            msleep( 100 );
        }

        // check movements
        dir = 0;
        dir |= ( kbd_state & KBD_IN_UP ? DIR_UP : 0 );
        dir |= ( kbd_state & KBD_IN_DOWN ? DIR_DOWN : 0 );
        dir |= ( kbd_state & KBD_IN_LEFT ? DIR_LEFT : 0 );
        dir |= ( kbd_state & KBD_IN_RIGHT ? DIR_RIGHT : 0 );
        if ( dir ) {
            scroll_map_scroll_viewport( dir, scroll_step );
            redraw_scroll_area();
            if ( debug_enabled )
                update_status_panel();
            do_perf_accounting();
        } else
            // measure only while moving
            reset_perfmeter();
    } // loop forever
}

#else // WALK

///////////////////////////////////////////////////////////////////////////
// Performance walk: walks a closed path over the map with steps of 1, 2, 4
// and 8 pixels, and then shows the FPS for each step and direction
///////////////////////////////////////////////////////////////////////////

// the path starts at (0,32), and never tries to move out of the map
#define NUM_SEGMENTS	8
struct {
    uint8_t dir;
    uint8_t num_pix;
    char *name;
} walk_path[ NUM_SEGMENTS ] = {
    { DIR_DOWN,			64, "D " },
    { DIR_DOWN | DIR_RIGHT,	32, "DR" },
    { DIR_RIGHT,		64, "R " },
    { DIR_RIGHT | DIR_UP,	32, "UR" },
    { DIR_UP,			64, "U " },
    { DIR_UP | DIR_LEFT,	32, "UL" },
    { DIR_LEFT,			64, "L " },
    { DIR_LEFT | DIR_DOWN,	32, "DL" },
};
// order for showing the results: U, D, L, R, UL, UR, DL, DR
uint8_t results_order[ NUM_SEGMENTS ] = { 4, 0, 6, 2, 5, 3, 7, 1 };

// steps of 1, 2, 4 and 8 pixels
#define NUM_STEPS	4
uint16_t walk_ticks[ NUM_STEPS ][ NUM_SEGMENTS ];

// The ZX counts time in 1/50 s, too coarse for the few frames of a lap with a
// big step: it does as many laps as pixels in the step, so that all steps are
// measured with the same number of frames.  The CPC counts in 1/300 s, and one
// lap is enough
#ifdef JSP_TARGET_ZX
#define NUM_LAPS( step )	( step )
#else
#define NUM_LAPS( step )	1
#endif

#if PIXELS_PER_BYTE == 2
#define RESULTS_HEADER	"   1px 2px 4px 8px"
#define RESULTS_FORMAT	"%2u.%u"
#else
#define RESULTS_HEADER	"    1px  2px  4px  8px"
#define RESULTS_FORMAT	" %2u.%u"
#endif

void show_results( void ) {
    static uint8_t s, seg, step, i;
    static uint16_t fps;

    clrscr();
    gotoxy( 0, 1 ); printf( "JSP FPS - %s", TARGET_NAME );
    gotoxy( 0, 3 ); printf( RESULTS_HEADER );
    for ( i = 0; i < NUM_SEGMENTS; i++ ) {
        seg = results_order[ i ];
        gotoxy( 0, 5 + i );
        printf( "%s", walk_path[ seg ].name );
        step = 1;
        for ( s = 0; s < NUM_STEPS; s++ ) {
            fps = get_fps_x10( walk_path[ seg ].num_pix / step * NUM_LAPS( step ), walk_ticks[ s ][ seg ] );
            step *= 2;
            printf( RESULTS_FORMAT, fps / 10, fps % 10 );
        }
    }
}

void run( void ) {
    static uint8_t s, seg, lap, step, i, n;
    static uint16_t start;

    // sdcc crashes with step = 1 << s
    step = 1;
    for ( s = 0; s < NUM_STEPS; s++ ) {
        for ( lap = 0; lap < NUM_LAPS( step ); lap++ )
            for ( seg = 0; seg < NUM_SEGMENTS; seg++ ) {
                n = walk_path[ seg ].num_pix / step;
                start = global_tick_counter;
                for ( i = 0; i < n; i++ ) {
                    scroll_map_scroll_viewport( walk_path[ seg ].dir, step );
                    redraw_scroll_area();
                }
                start = global_tick_counter - start;
                walk_ticks[ s ][ seg ] += start;
                print_fps( get_fps_x10( n, start ) );
            }
        step *= 2;
    }

    show_results();
    while (1);
}

#endif // WALK

void main( void ) {
    init_screen();
    init_offscreen();
    init_kbd();
    init_perfmeter();

    // initial setup and draw
    scroll_map_set_viewport_xy( 0, 32 );
    scroll_map_draw_viewport();
    redraw_scroll_area();

    run();
}
