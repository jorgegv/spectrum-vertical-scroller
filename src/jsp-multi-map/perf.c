#include <intrinsic.h>
#include <arch/z80.h>
#include <stdio.h>
#include <conio.h>

#include "build.h"

#ifdef JSP_TARGET_ZX
#include <spectrum.h>
#endif

// interrupt setup for performance accounting

volatile uint16_t global_tick_counter;

void my_isr( void ) __interrupt {
    global_tick_counter++;
}

void init_interrupts( void ) {
    intrinsic_di();
#ifdef JSP_TARGET_ZX
    zx_im2_init((void *) 0xE600, 0xE7);
    z80_bpoke(0xE7E7, 0xC3);
    z80_wpoke(0xE7E8, (uint16_t) my_isr);
#else
    // both ROMs are off (see init_screen), so the IM1 vector is in RAM
    z80_bpoke(0x0038, 0xC3);
    z80_wpoke(0x0039, (uint16_t) my_isr);
    intrinsic_im_1();
#endif
    global_tick_counter = 0;
    intrinsic_ei();
}

// performance accounting functions

uint16_t main_loop_counter;
uint16_t last_tick_counter;

void init_perfmeter( void ) {
    init_interrupts();
    reset_perfmeter();
}

void reset_perfmeter( void ) {
    main_loop_counter = 0;
    last_tick_counter = global_tick_counter;
}

uint16_t get_fps_x10( uint16_t frames, uint16_t ticks ) {
    return (uint32_t) frames * 10 * TICKS_PER_SECOND / ticks;
}

void print_fps( uint16_t fps_x10 ) {
    gotoxy( FPS_COL, FPS_ROW );
    printf( "FPS: %u.%u ", fps_x10 / 10, fps_x10 % 10 );
}

void do_perf_accounting( void ) {
    static uint16_t ticks;

    // count a new loop iteration
    main_loop_counter++;

    // if one second has passed, show FPS marker and reset perfmeter.  In the
    // slow modes the last iteration may end well after the second, so the real
    // elapsed time is used
    ticks = global_tick_counter - last_tick_counter;
    if ( ticks >= TICKS_PER_SECOND ) {
        print_fps( get_fps_x10( main_loop_counter, ticks ) );
        reset_perfmeter();
    }
}
