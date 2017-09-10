#!/usr/bin/perl
#
# p0parser.pl
# I wrote this because I couldn't find how to generate bmaps.p0 for the client.
# This just reads the daimonin.0 file and for each image, adds the nr, position,
# crc32 hash, size, and name to bmaps.p0 for use by the client
#  -- _people_ 20170909
#


use File::Slurp;
use String::CRC32;

$input_file = 'daimonin.0';
$output_file = 'bmaps.p0';

print 'Reading facepack file... ';
my $data = read_file($input_file);
print "Done.\n";

my $imgbuf;
my $imgnr;
my $position = 0;
my $crc;
my $len;
my $name;

open(my $out, '>', $output_file) or die "Could not open file for writing: $output_file Error: $!";

print "Parsing facepack file... ";

# The daimonin.0 file takes the following format:
# IMAGE (nr) (len) (name)\n
# <image data>
while ($data =~ /IMAGE (\d*) (\d*) (\S+)\n/g)
{
    $imgnr = $1;
    $len = $2;
    $name = $3;

    $position = $+[0];

    # The substr fetches the image from the data string
    # Then we calculate crc32 hash and convert it to hex
    $crc = sprintf("%x", crc32(substr($data, $position, $len)));

    print $out "$imgnr $position $crc  $len $name\n";
}

printf "Done.\nWriting $output_file... ";

close $out;

printf "Done.\n";


