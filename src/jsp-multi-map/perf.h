#ifndef _PERF_H
#define _PERF_H

#include <stdint.h>

// interrupts per second
#ifdef JSP_TARGET_ZX
#define TICKS_PER_SECOND 50
#else
#define TICKS_PER_SECOND 300
#endif

extern volatile uint16_t global_tick_counter;

void init_perfmeter( void );
void reset_perfmeter( void );
void do_perf_accounting( void );

// frames per second, multiplied by 10
uint16_t get_fps_x10( uint16_t frames, uint16_t ticks );
void print_fps( uint16_t fps_x10 );

#endif // _PERF_H
