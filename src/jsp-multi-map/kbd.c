#include <stdint.h>
#include <input.h>

#include "build.h"

// z88dk has no in_JoyKeyboard() for the CPC, so all keys are read with
// in_KeyPressed(), which reads the hardware on both platforms

struct {
    uint8_t key;
    uint8_t flag;
    uint16_t scancode;
} keys[] = {
    { 'q', KBD_IN_UP },
    { 'a', KBD_IN_DOWN },
    { 'o', KBD_IN_LEFT },
    { 'p', KBD_IN_RIGHT },
    { 's', KBD_IN_SPEED },
    { 'd', KBD_IN_DEBUG },
};
#define NUM_KEYS	( sizeof( keys ) / sizeof( keys[0] ) )

void init_kbd( void ) {
    uint8_t i;
    for ( i = 0; i < NUM_KEYS; i++ )
        keys[ i ].scancode = in_LookupKey( keys[ i ].key );
}

uint8_t kbd_read( void ) {
    uint8_t i, ret = 0;
    for ( i = 0; i < NUM_KEYS; i++ )
        if ( in_KeyPressed( keys[ i ].scancode ) )
            ret |= keys[ i ].flag;
    return ret;
}
