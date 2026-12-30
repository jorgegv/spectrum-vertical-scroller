#include <stdint.h>
#include <string.h>

#include "build.h"

// the main offscreen double buffer
#define OFFSCREEN_TOTAL_SIZE_BYTES	( SCROLL_AREA_EXTENDED_WIDTH_BYTES * SCROLL_AREA_EXTENDED_HEIGHT_LINES )
uint8_t offscreen[ OFFSCREEN_TOTAL_SIZE_BYTES ];

// the offscreen[] is again stored in column-major form, for fast vertical scrolling
uint8_t *offscreen_cell_address( uint8_t row, uint8_t col ) {
    return &offscreen[ ( col * SCROLL_AREA_EXTENDED_HEIGHT + row ) * 8 ];
}

///////////////////////////////////////////////
// SCROLLING FUNCTIONS
///////////////////////////////////////////////

// vertical scroll functions, for all targets
void offscreen_scroll_up_Npx( uint16_t num_pix ) __z88dk_callee;
void offscreen_scroll_down_Npx( uint16_t num_pix ) __z88dk_callee;

#if PIXELS_PER_BYTE == 8

///////////////////////////////////////////////////////////////////////////
// Horizontal scrolling with 8 pixels per byte (ZX, CPC Mode 2 and Mode 1 MONO)
///////////////////////////////////////////////////////////////////////////

void init_offscreen( void ) {
}

// internal function prototypes
void offscreen_scroll_right_1px( void );
void offscreen_scroll_right_2px( void );
void offscreen_scroll_right_4px( void );
void offscreen_scroll_right_8px( void );
void offscreen_scroll_right_Npx( uint16_t num_pix ) __z88dk_callee;
void offscreen_scroll_left_1px( void );
void offscreen_scroll_left_2px( void );
void offscreen_scroll_left_4px( void );
void offscreen_scroll_left_8px( void );
void offscreen_scroll_left_Npx( uint16_t num_pix ) __z88dk_callee;

///////////////////////////
// Driver functions
///////////////////////////

void offscreen_scroll_right_pixels( uint16_t num_pix ) {
    if ( num_pix & 0x01 )
    	offscreen_scroll_right_1px();
    if ( num_pix & 0x02 )
    	offscreen_scroll_right_Npx( 2 );
    if ( num_pix & 0x04 )
    	offscreen_scroll_right_4px();
    if ( num_pix & 0x08 )
    	offscreen_scroll_right_8px();
}

void offscreen_scroll_left_pixels( uint16_t num_pix ) {
    if ( num_pix & 0x01 )
    	offscreen_scroll_left_1px();
    if ( num_pix & 0x02 )
    	offscreen_scroll_left_Npx( 2 );
    if ( num_pix & 0x04 )
    	offscreen_scroll_left_4px();
    if ( num_pix & 0x08 )
    	offscreen_scroll_left_8px();
}

//////////////////
// SCROLL RIGHT //
//////////////////

// scroll the offscreen 1 pixel to the right
// this technique is done left to right
void offscreen_scroll_right_1px( void ) __naked {
__asm

	ld hl,_offscreen			;; first screen line
	ld a,SCROLL_AREA_EXTENDED_HEIGHT_LINES	;; number of lines
	ld de,SCROLL_AREA_EXTENDED_HEIGHT_LINES	;; needed for quick sum

line_1px:
	ld bc,hl				;; save line start address

	or a					;; C = 0

REPT SCROLL_AREA_EXTENDED_WIDTH
	rr (hl)					;; bring in C flag as MSB, then C = LSB
	ex af,af
	add hl,de
	ex af,af
ENDR

	ld hl,bc				;; restore start address
	inc hl					;; ...one line down

	dec a					;; iterate next line
	jp nz, line_1px

	ret

__endasm;
}

// scroll the offscreen 2 pixels to the right
// this technique is done right to left
// this routine is slower than running 2 calls to offscreen_scroll_right_1px() in sequence (!)
// it also introduces some garbage on the left, but it assumed that the left edge is redrawn
// periodically, and before the garbage enters the visible area
void offscreen_scroll_right_2px( void ) __naked {
__asm

	ld hl,_offscreen + OFFSCREEN_TOP_LINE_END_OFFSET	;; end of first screen line
	ld a,SCROLL_AREA_EXTENDED_HEIGHT_LINES			;; number of lines
	ld de,-SCROLL_AREA_EXTENDED_HEIGHT_LINES		;; bytes to substract for previous column
								;; needed for quick sum

line_2px:
	push af					;; save line counter
	push de					;; save quick sum

	ld b,SCROLL_AREA_EXTENDED_WIDTH

loop_line_2px:

	;; process byte at (HL)

	ld c,(hl)				;; C = current byte
	push hl					;; save ptr to current byte for later
	add hl,de				;; HL = ptr to left byte
	ld a,(hl)				;; A = left byte

	;; repeat the following block twice for 2 px scroll; 3 times for 3 px, etc.
	rr a					;; take lowest bit of previous byte into CF
	rr c					;; and store it into highest bit of current byte, rotating

	rr a					;; repeat as needed
	rr c

	ex (sp),hl				;; HL = ptr to current byte again
						;; and save ptr to left byte

	ld (hl),c				;; store processed byte
	pop hl					;; HL = ptr to left byte

	djnz loop_line_2px

	ld de, SCROLL_AREA_EXTENDED_WIDTH * SCROLL_AREA_EXTENDED_HEIGHT_LINES + 1	;; add for end of next line
	add hl,de

	pop de					;; restore quick sum
	pop af					;; restore line counter

	dec a					;; iterate next line
	jp nz, line_2px
	ret

__endasm;
}

// scroll the offscreen 4 pixels to the right
// this technique uses rrd instruction to shift 4 bits through the
// accumulator in a single instruction
void offscreen_scroll_right_4px( void ) __naked {
__asm

	ld hl,_offscreen			;; first screen line
	ld a,SCROLL_AREA_EXTENDED_HEIGHT_LINES	;; number of lines
	ld de,SCROLL_AREA_EXTENDED_HEIGHT_LINES	;; save for quick sum

line_4px:
	ld bc,hl				;; save start address

	ex af,af				;; save line counter
	xor a					;; A = 0

REPT SCROLL_AREA_EXTENDED_WIDTH
	rrd		;; rrd (hl)
	add hl,de				;; next column
ENDR

	ld hl,bc				;; restore start address
	inc hl					;; ...one line down

	ex af,af				;; restore line counter
	dec a
	jp nz,line_4px				;; iterate next line
	ret

__endasm;
}

// scroll the offscreen 8 pixels (1 column) to the right
// this technique is done right to left, bottom to top
// we scroll a full column on each iteration
// it also introduces some garbage on the left, but it assumed that the left edge is redrawn
// periodically, and before the garbage enters the visible area
void offscreen_scroll_right_8px( void ) __naked {
__asm

	;; HL = src, DE = dst

        ld de,_offscreen + OFFSCREEN_BOTTOM_LINE_END_OFFSET	;; bottom of last col
        ld hl,_offscreen + OFFSCREEN_BOTTOM_LINE_END_OFFSET - SCROLL_AREA_EXTENDED_HEIGHT_LINES	;; bottom of previous col

        ld a, SCROLL_AREA_EXTENDED_WIDTH		;; number of columns

column_8px:
        push hl						;; save next col top addr

REPT SCROLL_AREA_EXTENDED_HEIGHT_LINES
	ldd						;; mods BC,DE,HL
ENDR

	;; now HL points to the top of the current column
	pop de						;; DE = next col top addr (saved above)

	dec a						;; iterate column counter
	jp nz, column_8px

	ret
	
__endasm;
}


// scroll the offscreen N pixels to the right
// works the same as for 1px scroll, but repeating N times on each line
void offscreen_scroll_right_Npx( uint16_t num_pix ) __naked __z88dk_callee {
__asm

	pop hl					;; save retaddr
	pop bc					;; C = num_pix (param)
	push hl					;; push retaddr again

	ld hl,_offscreen			;; first screen line
	ld a,SCROLL_AREA_EXTENDED_HEIGHT_LINES	;; number of lines
	ld de,SCROLL_AREA_EXTENDED_HEIGHT_LINES	;; needed for quick sum

pre_n_line_1px:
	push bc					;; save C (num_pix) for later

n_line_1px:
	push hl					;; save line start address

	or a					;; CF = 0

REPT SCROLL_AREA_EXTENDED_WIDTH
	rr (hl)					;; bring in CF flag as MSB, then CF = LSB
	ex af,af
	add hl,de
	ex af,af
ENDR

	pop hl					;; restore start address

	dec c					;; iterate number of scrolled pixels
	jp nz, n_line_1px

	pop bc					;; if finished with this line, restore C = num_pix

	inc hl					;; ...one line down
	dec a					;; iterate next line
	jp nz, pre_n_line_1px

	ret

__endasm;
}

//////////////////
// SCROLL LEFT  //
//////////////////

// scroll the offscreen 1 pixel to the left
// this technique is done right to left
void offscreen_scroll_left_1px( void ) __naked {
__asm

	ld hl,_offscreen + OFFSCREEN_TOP_LINE_END_OFFSET	;; top of last col
	ld a,SCROLL_AREA_EXTENDED_HEIGHT_LINES			;; number of lines
	ld de,-SCROLL_AREA_EXTENDED_HEIGHT_LINES		;; needed for quick sum

line_1px_left:
	ld bc,hl				;; save line start address

	or a					;; C = 0

REPT SCROLL_AREA_EXTENDED_WIDTH
        rl (hl)                                 ;; bring in C flag as MSB, then C = LSB
        ex af,af
        add hl,de
        ex af,af
ENDR

	ld hl,bc				;; restore start address
	inc hl					;; ...one line down

	dec a					;; iterate next line
	jp nz, line_1px_left

	ret

__endasm;
}

// scroll the offscreen 2 pixels to the left
// this technique is done left to right
// this routine is slower than running 2 calls to offscreen_scroll_left_1px() in sequence (!)
// it also introduces some garbage on the right, but it assumed that the right edge is redrawn
// periodically, and before the garbage enters the visible area
void offscreen_scroll_left_2px( void ) __naked {
__asm

	ld hl,_offscreen					;; start of first screen line
	ld a,SCROLL_AREA_EXTENDED_HEIGHT_LINES			;; number of lines
	ld de,SCROLL_AREA_EXTENDED_HEIGHT_LINES			;; bytes to add for next column
								;; needed for quick sum

line_2px_left:
	push af					;; save line counter
	push de					;; save quick sum

	ld b,SCROLL_AREA_EXTENDED_WIDTH

loop_line_2px_left:

	;; process byte at (HL)

	ld c,(hl)				;; C = current byte
	push hl					;; save ptr to current byte for later
	add hl,de				;; HL = ptr to right byte
	ld a,(hl)				;; A = right byte

	;; repeat the following block twice for 2 px scroll; 3 times for 3 px, etc.
	rl a					;; take MSB of next byte into CF
	rl c					;; and store it into LSB of current byte, rotating

	rl a					;; repeat as needed
	rl c

	ex (sp),hl				;; HL = ptr to current byte again
						;; and save ptr to right byte

	ld (hl),c				;; store processed byte
	pop hl					;; HL = ptr to left byte

	djnz loop_line_2px_left

	ld de,1 - SCROLL_AREA_EXTENDED_WIDTH * SCROLL_AREA_EXTENDED_HEIGHT_LINES	;; add for start of next line
	add hl,de

	pop de					;; restore quick sum
	pop af					;; restore line counter

	dec a					;; iterate next line
	jp nz, line_2px_left
	ret

__endasm;
}

// scroll the offscreen 4 pixels to the left
// this technique uses rld instruction to shift 4 bits through the
// accumulator in a single instruction
void offscreen_scroll_left_4px( void ) __naked {
__asm

	ld hl,_offscreen + OFFSCREEN_TOP_LINE_END_OFFSET	;; top of last col
	ld a,SCROLL_AREA_EXTENDED_HEIGHT_LINES			;; number of lines
	ld de,-SCROLL_AREA_EXTENDED_HEIGHT_LINES		;; save for quick sum

line_4px_left:
	ld bc,hl				;; save start address

	ex af,af				;; save line counter
	xor a					;; A = 0

REPT SCROLL_AREA_EXTENDED_WIDTH
	rld		;; rld (hl)
	add hl,de				;; next column
ENDR

	ld hl,bc				;; restore start address
	inc hl					;; ...one line down

	ex af,af				;; restore line counter
	dec a
	jp nz,line_4px_left			;; iterate next line
	ret

__endasm;
}

// scroll the offscreen 8 pixels (1 column) to the left
// this technique is done left to right
// we scroll a full column on each iteration
// it also introduces some garbage on the right, but it assumed that the right edge is redrawn
// periodically, and before the garbage enters the visible area
void offscreen_scroll_left_8px( void ) __naked {
__asm

	;; HL = src, DE = dst

        ld de,_offscreen					;; top of first col
        ld hl,_offscreen + SCROLL_AREA_EXTENDED_HEIGHT_LINES	;; top of next col

        ld a, SCROLL_AREA_EXTENDED_WIDTH		;; number of columns

column_8px_left:
        push hl						;; save next col top addr

REPT SCROLL_AREA_EXTENDED_HEIGHT_LINES
	ldi						;; mods BC,DE,HL
ENDR

	;; now HL points to the top of the current column
	pop de						;; DE = next col top addr (saved above)

	dec a						;; iterate column counter
	jp nz, column_8px_left

	ret
	
__endasm;
}

// scroll the offscreen N pixels to the left
// works the same as for 1px scroll, but repeating N times on each line
void offscreen_scroll_left_Npx( uint16_t num_pix ) __naked __z88dk_callee {
__asm

	pop hl							;; save retaddr
	pop bc							;; C = num_pix (param)
	push hl							;; push retaddr again

	ld hl,_offscreen + OFFSCREEN_TOP_LINE_END_OFFSET	;; first screen line
	ld a,SCROLL_AREA_EXTENDED_HEIGHT_LINES			;; number of lines
	ld de,-SCROLL_AREA_EXTENDED_HEIGHT_LINES		;; needed for quick sum

pre_n_line_1px_left:
	push bc						;; save C (num_pix) for later

n_line_1px_left:
	push hl						;; save line start address

	or a						;; CF = 0

REPT SCROLL_AREA_EXTENDED_WIDTH
	rl (hl)						;; bring in CF flag as MSB, then CF = LSB
	ex af,af
	add hl,de
	ex af,af
ENDR

	pop hl						;; restore start address

	dec c						;; iterate number of scrolled pixels
	jp nz, n_line_1px_left

	pop bc						;; if finished with this line, restore C = num_pix

	inc hl						;; ...one line down
	dec a						;; iterate next line
	jp nz, pre_n_line_1px_left

	ret

__endasm;
}

//////////////////////////////////
// Specialized scroll functions
//////////////////////////////////

// scrolls right a horizontal row of tiles N pixels (used to scroll the hidden borders)
void offscreen_scroll_left_Npx_tile_row( void *start, uint16_t num_pix ) __naked __z88dk_callee __smallc {
__asm

	pop de					;; save retaddr
	pop bc					;; C = num_pix (param)
	pop hl					;; HL = start addr of first line
	push de					;; push retaddr again

	ld de,( SCROLL_AREA_EXTENDED_WIDTH - 1 ) * SCROLL_AREA_EXTENDED_HEIGHT_PIX
	add hl,de					;; right-most byte of the top line
	ld a,SCROLL_MAP_TILE_HEIGHT_PIX			;; number of lines
	ld de,-SCROLL_AREA_EXTENDED_HEIGHT_LINES	;; needed for quick sum

pre_n_line_1px_tr:
	push bc					;; save C (num_pix) for later

n_line_1px_tr:
	push hl					;; save line start address

	or a					;; CF = 0

REPT SCROLL_AREA_EXTENDED_WIDTH
	rl (hl)					;; bring in CF flag as MSB, then CF = LSB
	ex af,af				;; save CF
	add hl,de
	ex af,af				;; restore CF
ENDR

	pop hl					;; restore start address

	dec c					;; iterate number of scrolled pixels
	jp nz, n_line_1px_tr

	pop bc					;; if finished with this line, restore C = num_pix

	inc hl					;; ...one line down

	dec a					;; iterate next line
	jp nz, pre_n_line_1px_tr

	ret

__endasm;
}

void offscreen_scroll_left_8px_tile_row( void *start, uint16_t num_pix ) __naked __smallc __z88dk_callee {
__asm

	pop hl		;; save ret addr
	pop bc		;; C = num_pix
	pop de		;; DE = start addr
	push hl		;; push ret addr again

	;; HL = src, DE = dst

	push de
	ld hl,de
        ld de,SCROLL_AREA_EXTENDED_HEIGHT_LINES
        add hl,de
        pop de

        ld a, SCROLL_AREA_EXTENDED_WIDTH	;; number of columns

column_8px_left_tr:
        push hl					;; save next col top addr
        push hl

REPT SCROLL_MAP_TILE_HEIGHT_PIX
	ldi					;; mods BC,DE,HL
ENDR

	pop hl					;; HL = next col top addr
	ld de, SCROLL_AREA_EXTENDED_HEIGHT_LINES
	add hl,de				;; skip to next-next col
	pop de					;; DE = next col addr
	
	dec a						;; iterate column counter
	jp nz, column_8px_left_tr

	ret
	
__endasm;
}

void offscreen_scroll_left_tile_row( void *start, uint16_t num_pix ) __smallc __z88dk_callee {
    while ( num_pix > 8 ) {
    	offscreen_scroll_left_8px_tile_row( start, num_pix );
    	num_pix -= 8;
    }
    offscreen_scroll_left_Npx_tile_row( start, num_pix );
}

#else // PIXELS_PER_BYTE == 8

///////////////////////////////////////////////////////////////////////////
// Horizontal scrolling with 2 or 4 pixels per byte (CPC Modes 0 and 1)
//
// The bits of a pixel are not contiguous in the byte, so the byte can't be
// shifted with RR / RL / RRD / RLD as above.  A scroll of N pixels is done as:
//
// - N / PIXELS_PER_BYTE whole byte columns: as the columns are contiguous in
//   memory, this is the vertical scroll routine with an offset of that many
//   columns
//
// - N % PIXELS_PER_BYTE pixels, in a single pass: each new byte has some
//   pixels of the current byte and some of its neighbour, all of them rotated
//   inside the byte with a precalculated table
//
// As in some of the routines above, garbage enters in the hidden band on the
// side that is left empty, which is redrawn before it gets into view
///////////////////////////////////////////////////////////////////////////

#if PIXELS_PER_BYTE == 4
#define ROTATE_RIGHT_1PX(v)	( ( ( (v) & 0xEE ) >> 1 ) | ( ( (v) & 0x11 ) << 3 ) )
// masks for the N rightmost / leftmost pixels in a byte
uint8_t right_pixels_mask[] = { 0x00, 0x11, 0x33, 0x77 };
uint8_t left_pixels_mask[]  = { 0x00, 0x88, 0xCC, 0xEE };
#else
#define ROTATE_RIGHT_1PX(v)	( ( ( (v) & 0xAA ) >> 1 ) | ( ( (v) & 0x55 ) << 1 ) )
uint8_t right_pixels_mask[] = { 0x00, 0x55 };
uint8_t left_pixels_mask[]  = { 0x00, 0xAA };
#endif

// 256-byte tables, page aligned: table N rotates the pixels in a byte N+1
// positions to the right.  One extra page for the alignment
#define NUM_ROTATE_TABLES	( PIXELS_PER_BYTE - 1 )
uint8_t rotate_tables_space[ 256 * ( NUM_ROTATE_TABLES + 1 ) ];
uint8_t rotate_tables_page;

// parameters for the subbyte routines: page of the rotation table, and mask
// for the pixels that come from the neighbour byte
uint8_t subbyte_table_page;
uint8_t subbyte_mask;

void init_offscreen( void ) {
    static uint8_t t, v;
    static uint16_t i;
    static uint8_t *table;

    table = (uint8_t *)( ( (uint16_t) rotate_tables_space + 255 ) & 0xFF00 );
    rotate_tables_page = (uint16_t) table >> 8;
    for ( i = 0; i < 256; i++ ) {
        v = i;
        for ( t = 0; t < NUM_ROTATE_TABLES; t++ ) {
            v = ROTATE_RIGHT_1PX( v );
            table[ 256 * t + i ] = v;
        }
    }
}

// scroll the offscreen less than 1 byte to the right
// done bottom to top, right to left: all pointers just decrement
void offscreen_scroll_right_subbyte( void ) __naked {
__asm
	push ix

	ld a,(_subbyte_table_page)
	ld b,a					;; B = rotation table
	ld a,(_subbyte_mask)
	ld ixl,a				;; IXL = mask for neighbour pixels
	ld ixh,SCROLL_AREA_EXTENDED_WIDTH_BYTES	;; IXH = number of columns

	ld hl,_offscreen + OFFSCREEN_BOTTOM_LINE_END_OFFSET	;; HL = current byte
	ld de,_offscreen + OFFSCREEN_BOTTOM_LINE_END_OFFSET - SCROLL_AREA_EXTENDED_HEIGHT_LINES	;; DE = byte to the left

column_right_subbyte:

REPT SCROLL_AREA_EXTENDED_HEIGHT_LINES
	ld a,(de)
	xor (hl)
	and ixl
	xor (hl)				;; masked pixels from (DE), the rest from (HL)
	ld c,a
	ld a,(bc)				;; rotate them
	ld (hl),a
	dec hl
	dec de
ENDR

	dec ixh
	jp nz,column_right_subbyte

	pop ix
	ret
__endasm;
}

// scroll the offscreen less than 1 byte to the left
// done top to bottom, left to right: all pointers just increment
void offscreen_scroll_left_subbyte( void ) __naked {
__asm
	push ix

	ld a,(_subbyte_table_page)
	ld b,a					;; B = rotation table
	ld a,(_subbyte_mask)
	ld ixl,a				;; IXL = mask for neighbour pixels
	ld ixh,SCROLL_AREA_EXTENDED_WIDTH_BYTES	;; IXH = number of columns

	ld hl,_offscreen			;; HL = current byte
	ld de,_offscreen + SCROLL_AREA_EXTENDED_HEIGHT_LINES	;; DE = byte to the right

column_left_subbyte:

REPT SCROLL_AREA_EXTENDED_HEIGHT_LINES
	ld a,(de)
	xor (hl)
	and ixl
	xor (hl)				;; masked pixels from (DE), the rest from (HL)
	ld c,a
	ld a,(bc)				;; rotate them
	ld (hl),a
	inc hl
	inc de
ENDR

	dec ixh
	jp nz,column_left_subbyte

	pop ix
	ret
__endasm;
}

// the same, for a horizontal row of tiles
void offscreen_scroll_left_subbyte_tile_row( void *start ) __naked __z88dk_fastcall {
__asm
	push ix

	ld a,(_subbyte_table_page)
	ld b,a					;; B = rotation table
	ld a,(_subbyte_mask)
	ld ixl,a				;; IXL = mask for neighbour pixels
	ld ixh,SCROLL_AREA_EXTENDED_WIDTH_BYTES	;; IXH = number of columns

	;; HL = current byte (param)
	ld de,SCROLL_AREA_EXTENDED_HEIGHT_LINES
	ex de,hl
	add hl,de
	ex de,hl				;; DE = byte to the right

column_left_subbyte_tr:

REPT SCROLL_MAP_TILE_HEIGHT_PIX
	ld a,(de)
	xor (hl)
	and ixl
	xor (hl)
	ld c,a
	ld a,(bc)
	ld (hl),a
	inc hl
	inc de
ENDR

	;; top of the next column
	ld de,SCROLL_AREA_EXTENDED_HEIGHT_LINES - SCROLL_MAP_TILE_HEIGHT_PIX
	add hl,de
	push hl
	ld de,SCROLL_AREA_EXTENDED_HEIGHT_LINES
	add hl,de
	ex de,hl
	pop hl

	dec ixh
	jp nz,column_left_subbyte_tr

	pop ix
	ret
__endasm;
}

void set_subbyte_params_right( uint8_t num_pix ) {
    subbyte_table_page = rotate_tables_page + num_pix - 1;
    subbyte_mask = right_pixels_mask[ num_pix ];
}

// rotating left N pixels is rotating right PIXELS_PER_BYTE - N
void set_subbyte_params_left( uint8_t num_pix ) {
    subbyte_table_page = rotate_tables_page + PIXELS_PER_BYTE - num_pix - 1;
    subbyte_mask = left_pixels_mask[ num_pix ];
}

void offscreen_scroll_right_pixels( uint16_t num_pix ) {
    if ( num_pix >= PIXELS_PER_BYTE )
    	offscreen_scroll_down_Npx( num_pix / PIXELS_PER_BYTE * SCROLL_AREA_EXTENDED_HEIGHT_LINES );
    if ( num_pix % PIXELS_PER_BYTE ) {
    	set_subbyte_params_right( num_pix % PIXELS_PER_BYTE );
    	offscreen_scroll_right_subbyte();
    }
}

void offscreen_scroll_left_pixels( uint16_t num_pix ) {
    if ( num_pix >= PIXELS_PER_BYTE )
    	offscreen_scroll_up_Npx( num_pix / PIXELS_PER_BYTE * SCROLL_AREA_EXTENDED_HEIGHT_LINES );
    if ( num_pix % PIXELS_PER_BYTE ) {
    	set_subbyte_params_left( num_pix % PIXELS_PER_BYTE );
    	offscreen_scroll_left_subbyte();
    }
}

// scrolls left a horizontal row of tiles N pixels (used to scroll the hidden borders)
void offscreen_scroll_left_tile_row( void *start, uint16_t num_pix ) __smallc __z88dk_callee {
    static uint8_t c;
    static uint8_t *dst;
    static uint16_t offset;

    if ( num_pix >= PIXELS_PER_BYTE ) {
        offset = num_pix / PIXELS_PER_BYTE * SCROLL_AREA_EXTENDED_HEIGHT_LINES;
        dst = start;
        for ( c = 0; c < SCROLL_AREA_EXTENDED_WIDTH_BYTES; c++ ) {
            memcpy( dst, dst + offset, SCROLL_MAP_TILE_HEIGHT_PIX );
            dst += SCROLL_AREA_EXTENDED_HEIGHT_LINES;
        }
    }
    if ( num_pix % PIXELS_PER_BYTE ) {
        set_subbyte_params_left( num_pix % PIXELS_PER_BYTE );
        offscreen_scroll_left_subbyte_tile_row( start );
    }
}

#endif // PIXELS_PER_BYTE == 8

/////////////////////
// SCROLL UP/DOWN  //
/////////////////////

// scroll the offscreen N pixels down
// works bottom to up, right to left
void offscreen_scroll_down_Npx( uint16_t num_pix ) __naked __z88dk_callee {
__asm
    pop hl      ;; save retaddr
    pop bc      ;; BC = num_pix
    push hl     ;; restore retaddr

    ld hl,_offscreen + OFFSCREEN_BOTTOM_LINE_END_OFFSET	;; HL = bottom line right (dst)
    ld de,hl						;; save dst addr

    or a
    sbc hl,bc						;; HL = num_pix lines before (src)

    ld a,SCROLL_AREA_EXTENDED_WIDTH_BYTES			;; column iterator

loop_down_column:

REPT SCROLL_AREA_EXTENDED_HEIGHT_LINES
    ldd							;; transfer bytes
ENDR

    ;; with this setup, HL and DE are already set for prev column

    dec a						;; iterate column loop
    jp nz, loop_down_column

    ret
__endasm;
}

// scroll the offscreen N pixels up
// works up to bottom, left to right
void offscreen_scroll_up_Npx( uint16_t num_pix ) __naked __z88dk_callee {
__asm
    pop hl      ;; save retaddr
    pop bc      ;; BC = num_pix
    push hl     ;; restore retaddr

    ld hl,_offscreen					;; HL = top line left (dst)
    ld de,hl						;; save dst addr
    add hl,bc    					;; HL = num_pix lines below (src)

    ld a,SCROLL_AREA_EXTENDED_WIDTH_BYTES			;; column iterator

loop_up_column:

REPT SCROLL_AREA_EXTENDED_HEIGHT_LINES
    ldi							;; transfer bytes
ENDR

    ;; with this setup, HL and DE are already set for next column

    dec a						;; iterate column loop
    jp nz, loop_up_column

    ret
__endasm;
}

void offscreen_scroll_up_pixels( uint16_t num_pix ) {
    offscreen_scroll_up_Npx( num_pix );
}

void offscreen_scroll_down_pixels( uint16_t num_pix ) {
    offscreen_scroll_down_Npx( num_pix );
}

// scrolls down a vertical column of tiles N pixels (used to scroll the hidden borders)
void offscreen_scroll_up_tile_col( void *start, uint16_t num_pix ) __naked __smallc __z88dk_callee {
__asm
	
    pop de      ;; save retaddr
    pop bc      ;; C = num_pix
    pop hl	;; HL = start address
    push de     ;; restore retaddr

    ld de,hl						;; save dst addr
    add hl,bc    					;; HL = num_pix lines before (src)

    ld a,SCROLL_MAP_TILE_WIDTH_BYTES				;; column iterator

loop_down_column_tc:

REPT SCROLL_AREA_EXTENDED_HEIGHT_LINES
    ldi							;; transfer bytes
ENDR

    ;; with this setup, HL and DE are already set for prev column

    dec a						;; iterate column loop
    jp nz, loop_down_column_tc

    ret
__endasm;
}
