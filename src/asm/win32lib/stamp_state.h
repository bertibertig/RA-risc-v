/*
 * State shared by stamp.cpp (STAMP.ASM) and stmpcach.cpp (STMPCACH.ASM): the asm kept these as global
 * data in STAMP.ASM (LastIconset, StampPtr, IsTrans, MapPtr, IconWidth, IconHeight, IconSize, IconCount)
 * and Init_Stamps fills them from an icon set header. Nothing in the C++ game uses them, so they live in
 * a namespace here instead of being exported under their asm names.
 */
#ifndef RA_ASM_STAMP_STATE_H
#define RA_ASM_STAMP_STATE_H

namespace AsmStamp {
extern const unsigned char *LastIconset; /* last icon set Init_Stamps saw */
extern const unsigned char *StampPtr;    /* icon pixel data */
extern const unsigned char *IsTrans;     /* one "has transparent pixels" flag per icon */
extern const unsigned char *MapPtr;      /* icon number map */
extern unsigned IconWidth;
extern unsigned IconHeight;
extern unsigned IconSize;                /* IconWidth * IconHeight */
extern unsigned IconCount;
void Init_Stamps(const void *icondata);
}

#endif
