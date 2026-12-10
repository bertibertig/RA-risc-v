/*
 * Replaces WIN32LIB/SHAPE/SHAPE.ASM.
 *
 * _ShapeBuffer / _ShapeBufferSize: the global scratch buffer used to decompress shapes
 *   (the asm also exported the aliases ShapeBuffer / ShapeBufferSize as labels of the same storage;
 *   nothing in the C++ code uses those names, so only the underscore names exist here).
 * Set_Shape_Buffer: stores the buffer pointer and its size in those two globals.
 *
 * Doubts: none.
 */
#include "gbuffer.h"
#include "shape.h"

extern "C" {
char *_ShapeBuffer = 0;
long _ShapeBufferSize = 0;
}

void __cdecl Set_Shape_Buffer(void const *buffer, int size)
{
	_ShapeBufferSize = size;
	_ShapeBuffer = (char *)buffer;
}
