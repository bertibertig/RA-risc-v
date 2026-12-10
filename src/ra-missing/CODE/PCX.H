/*
 * PCX.H is missing from the EA Red Alert release (CODE/FUNCTION.H includes it under WIN32,
 * CODE/WRITEPCX.CPP uses it). Reconstructed from its use: PCX_HEADER comes from FILEPCX.H (same
 * structure in CODE/, WIN32LIB/IFF and WIN32LIB/INCLUDE), plus the declaration of the Red Alert writer.
 */
#ifndef RA_MISSING_PCX_H	// not PCX_H: FILEPCX.H uses that guard
#define RA_MISSING_PCX_H
#include "filepcx.h"
class FileClass;
class GraphicBufferClass;
class PaletteClass;
int Write_PCX_File(FileClass &file, GraphicBufferClass &pic, PaletteClass *palette);
#endif
