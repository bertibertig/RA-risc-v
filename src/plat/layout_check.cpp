/*
 * Layout check (decision D7): the game reads its data files straight into structures, so those must have
 * exactly the byte layout of 1996 (Watcom, packed to 1 byte). watcom_gcc.h packs every game structure;
 * these checks stop the build if a file-format structure ever comes out with a different size.
 * The sizes are those of the file formats (MIX, PCX, AUD, LCW/IFF, WSA/keyframe animations).
 */
/* only to look at private types; sizes do not depend on access */
#define private public
#define protected public
#include "function.h"
#include "filepcx.h"
#include "iff.h"

#define CHECK_SIZE(type, bytes) static_assert(sizeof(type) == (bytes), #type " must be " #bytes " bytes (file format)")

CHECK_SIZE(MixFileClass<CCFileClass>::SubBlock, 12);   // MIX index entry: CRC, offset, size
CHECK_SIZE(MixFileClass<CCFileClass>::FileHeader, 6);  // MIX file header: count, size
CHECK_SIZE(PCX_HEADER, 128);                           // PCX picture header
CHECK_SIZE(AUDHeaderType, 12);                         // AUD sound header
CHECK_SIZE(CompHeaderType, 8);                         // compressed picture/data header
CHECK_SIZE(long, 4);                                   // file formats count 32-bit longs
CHECK_SIZE(short, 2);
CHECK_SIZE(void *, 4);                                 // the game stores pointers in 32-bit fields
