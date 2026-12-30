#ifndef _KBD_H
#define _KBD_H

#include <stdint.h>

#define KBD_IN_UP	0x01
#define KBD_IN_DOWN	0x02
#define KBD_IN_LEFT	0x04
#define KBD_IN_RIGHT	0x08
#define KBD_IN_SPEED	0x40
#define KBD_IN_DEBUG	0x80

void init_kbd( void );
uint8_t kbd_read( void );

#endif // _KBD_H
