/* burgerplat.h -- BurgerLib's platform-layer records; types only. Notes: Research/notes/atplat.md */
#ifndef BURGERPLAT_H
#define BURGERPLAT_H

#include "burgertypes.h"

/* the doubly-linked list */
typedef struct ListNode {
    struct ListNode *next;                       /* +0x00 */
    struct ListNode *prev;                       /* +0x04 */
    void *data;                                  /* +0x08 */
} ListNode;

typedef struct ListRec {
    ListNode *head;                              /* +0x00 */
    ListNode *tail;                              /* +0x04 */
    ULong count;                                 /* +0x08 */
} ListRec;

/* BurgerLib's parsed-audio descriptor */
typedef struct AudioDesc {
    Word8                  *SoundPtr;
    ULong                  SoundLength;
    ULong                  DataType;
    ULong                  SampleRate;
    ULong                  Extra1;
    ULong                  Extra2;
    ULong                  Extra3;
    ULong                  SampleCount;
    float                  TimeInSeconds;
} AudioDesc;

#endif
