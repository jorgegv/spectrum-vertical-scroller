#!/usr/bin/env perl

# Converts a .tile file (pixels as '#' and '-') to a C array, for screens with
# 8, 4 or 2 pixels per byte.  Pixels '#' are drawn in pen 1, the rest in pen 0.
# The data is stored in byte columns.
#
# usage: tile2c.pl <pixels-per-byte> <file.tile>

use strict;
use warnings;

# byte value of each pixel set to pen 1, left to right
my %pen1 = (
    8 => [ 0x80, 0x40, 0x20, 0x10, 0x08, 0x04, 0x02, 0x01 ],	# ZX, CPC Mode 2, CPC Mode 1 MONO
    4 => [ 0x80, 0x40, 0x20, 0x10 ],				# CPC Mode 1
    2 => [ 0x80, 0x40 ],					# CPC Mode 0
);

my ( $ppb, $file ) = @ARGV;
die "usage: $0 <8|4|2> <file.tile>\n" unless $file and $pen1{ $ppb };

open my $in, '<', $file or die "$file: $!\n";
chomp( my @lines = <$in> );
close $in;
/^[-#]{16}$/ or die "$file: bad line '$_'\n" for @lines;

my @bytes;
for ( my $col = 0; $col < 16; $col += $ppb ) {
    for my $line ( @lines ) {
        my $byte = 0;
        for my $p ( 0 .. $ppb - 1 ) {
            $byte |= $pen1{ $ppb }[ $p ] if substr( $line, $col + $p, 1 ) eq '#';
        }
        push @bytes, sprintf( '0x%02x', $byte );
    }
}

my ( $name ) = $file =~ m{([^/]+)\.tile$};
print "#include <stdint.h>\n\nuint8_t ${name}_tile[] = {\n";
print '    ', join( ', ', splice( @bytes, 0, 16 ) ), ",\n" while @bytes;
print "};\n";
