/*
 * Replaces the Watcom inline assembly (#pragma aux) for outrgb in CODE/RGB.H.
 *
 * outrgb(red, green, blue)  wrote the three colour guns to the VGA DAC data port (0x3C9). There is no VGA
 *                           hardware on the port's targets: does nothing. (The game only uses it in
 *                           RGBClass::Raw_Set, the DOS palette path; under Win95 the palette goes through
 *                           Set_Palette_Range / DirectDraw.) outportb from the same header is defined
 *                           once, in jshell.cpp.
 */

extern void outrgb(unsigned char red, unsigned char green, unsigned char blue);

void outrgb(unsigned char red, unsigned char green, unsigned char blue)
{
	(void)red;
	(void)green;
	(void)blue;
}
