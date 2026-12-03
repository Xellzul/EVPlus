/* toolbox.cpp -- small Mac Toolbox calls the game makes: the clocks, QuickDraw's Random, StringToNum and NumToString,
   DebugStr, GetIndString, ParamText and Alert, Delay, ExitToShell */

#include <time.h>

#include "burger.h"
#include "endianswap.h"
#include "platform.h"
#include "player.h"

void Microseconds(UnsignedWide *now)
{
    uint64_t us = PlatMicroseconds();

    now->lo = (uint32_t)us;
    now->hi = (uint32_t)(us >> 32);
}

void GetDateTime(uint32_t *secs)
{
    *secs = PlatLocalSeconds1904();
}

/* measured: optional sign, then decimal digits up to the first other character (" 12" is 0, "12a3" is 12),
   wrapping on overflow */
void StringToNum(const unsigned char *str, int32_t *value)
{
    uint32_t v = 0;
    int i = 1, n = str[0], neg = 0;

    if (i <= n && (str[i] == '-' || str[i] == '+')) {
        neg = str[i] == '-';
        i++;
    }
    for (; i <= n && str[i] >= '0' && str[i] <= '9'; i++)
        v = v * 10u + (uint32_t)(str[i] - '0');
    *value = (int32_t)(neg ? 0u - v : v);
}

/* QuickDraw's generator; randSeed starts at 1 (measured: 16807, 15089, -21287, ...) */
static uint32_t gRandSeed = 1;

short Random(void)
{
    short r;

    gRandSeed = (uint32_t)(((uint64_t)gRandSeed * 16807u) % 0x7fffffffu);
    r = (short)(gRandSeed & 0xffff);
    if (r == -32768)
        r = 0;
    return r;
}

/* seeds Random; the headless test driver calls it */
void SetQDGlobalsRandomSeed(int32_t seed)
{
    gRandSeed = (uint32_t)seed;
}

void DebugStr(const char *message)
{
    char buf[260];
    int n = (unsigned char)message[0];

    memcpy(buf, message + 1, (size_t)n);
    buf[n] = '\0';
    PlatDebugLog(buf);
}

/* the STR# resource's string number `index' (from 1); "" for a missing list or an index outside it */

// FUNCTION: EVNOVA 0x004b8ca0
void GetIndString(unsigned char *str, int strListID, int index)
{
    Handle h;
    const unsigned char *base;
    uint32_t size, offset;
    unsigned short count;

    str[0] = 0;
    h = GetResource(kStringListType, strListID);
    if (h == NULL)
        return;
    LockAHandle(h);
    base = (const unsigned char *)*h;
    size = GetAHandleSize(h);
    if (size >= sizeof(StringListRec)) {
        count = SwapEndianShort(&((const StringListRec *)base)->count);
        offset = sizeof(StringListRec);
        if (index >= 1 && index <= count) {
            while (--index != 0 && offset < size)
                offset += base[offset] + 1;
            /* the length byte and its text must fit */
            if (offset < size && base[offset] < size - offset)
                memcpy(str, base + offset, base[offset] + 1);
        }
    }
    ReleaseResource(h);
}

/* GetTime (mac (Toolbox GetTime shim)). */
// FUNCTION: EVNOVA 0x004bbb10
void GetTime(DateTimeRec *dtr)
{
    time_t now;
    struct tm *t;

    now = time(NULL);
    t = localtime(&now);
    dtr->year = t->tm_year + 1900;
    dtr->month = t->tm_mon + 1;
    dtr->day = t->tm_mday;
    dtr->hour = t->tm_hour;
    dtr->minute = t->tm_min;
    dtr->second = t->tm_sec;
    dtr->dayOfWeek = t->tm_wday + 1;
}

/* NumberToAscii with a minus sign for a negative value. */
static char *SignedNumberToAscii(char *dst, int32_t value, uint32_t flags)
{
    if (value < 0) {
        *dst++ = '-';
        value = -value;
    }
    return NumberToAscii(dst, value, flags);
}

// FUNCTION: EVNOVA 0x004bbce0
void NumToString(int32_t value, unsigned char *str)
{
    char text[256];

    SignedNumberToAscii(text, value, 0);
    CStr2PStr((char *)str, text);
}

/* the window and GL go before exit(): libraries' own exit handlers run before ours */
// FUNCTION: EVNOVA 0x004bbd30
void ExitToShell(void)
{
    ShutdownWinGame();
    PlatQuit();
    exit(0);
}

char gParamText0[256];
char gParamText1[256];
char gParamText2[256];
char gParamText3[256];

#define kResourceErrorCode 0x83

// FUNCTION: EVNOVA 0x004bbf90
void ParamText(const unsigned char *p0, const unsigned char *p1,
               const unsigned char *p2, const unsigned char *p3)
{
    gParamText0[0] = 0;
    gParamText1[0] = 0;
    gParamText2[0] = 0;
    gParamText3[0] = 0;
    if (p0 != NULL && p0[0] != 0) {
        memcpy(gParamText0, p0 + 1, p0[0]);
        gParamText0[p0[0]] = 0;
    }
    if (p1 != NULL && p1[0] != 0) {
        memcpy(gParamText1, p1 + 1, p1[0]);
        gParamText1[p1[0]] = 0;
    }
    if (p2 != NULL && p2[0] != 0) {
        memcpy(gParamText2, p2 + 1, p2[0]);
        gParamText2[p2[0]] = 0;
    }
    if (p3 != NULL && p3[0] != 0) {
        memcpy(gParamText3, p3 + 1, p3[0]);
        gParamText3[p3[0]] = 0;
    }
}

// FUNCTION: EVNOVA 0x004bc070
short Alert(short code, void *filterProc)
{
    char message[1024];

    if (code == kResourceErrorCode)
        sprintf(message, "Resource ID:  %s\nCode: %s\n%s",
                gParamText0, gParamText1, gParamText2);
    else
        sprintf(message, "%s %s %s", gParamText0, gParamText1, gParamText2);
    ShowAlert("", message);
    return 1;
}

// FUNCTION: EVNOVA 0x004bc0e0
void Delay(uint32_t ticks, uint32_t *finalTicks)
{
    LastTick = ReadTick();
    WaitTicks(ticks);
}

// FUNCTION: EVNOVA 0x004bc300
void SysBeep(short duration)
{
}
