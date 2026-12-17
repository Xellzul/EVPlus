/* crashlog.cpp -- debug logging. Notes: Research/notes/crashlog.md */

#include <stdarg.h>
#include <string>
#include "crashlog.h"
#include "platform.h"
#include "buildversion.h"
#include "text.h"
#include "engine/core/log.hpp"

// FUNCTION: EVNOVA 0x00470000
// MAC: _crashlog_open i386 0x000a4778 ppc 0x000b02bc
void crashlog_open(const char *name)
{
    DateTimeRec dtr;
    char when[96];
    FILE *file;
    int hour;

    file = PlatFileOpen(name, "r");
    if (file == NULL)
        return;
    fclose(file);
    StartLog(PlatFileOpen(name, "w"));
    if (!LogIsOpen())
        return;
    GetTime(&dtr);
    hour = dtr.hour > 12 ? dtr.hour - 12 : dtr.hour;
    snprintf(when, sizeof when, "Output on %i/%i/%i at %i:%02i %s", dtr.month, dtr.day, dtr.year, hour, dtr.minute,
             dtr.hour < 12 ? "AM" : "PM");
    Log(std::string("EV Plus ") + BuildVersion() + " debug log\n");
    Log(std::string(when) + "\n");
}

// FUNCTION: EVNOVA 0x00470120
// MAC: _crashlog_print i386 0x000a48cc ppc 0x000b040c
void crashlog_print(const char *str)
{
    if (!LogIsOpen())
        return;
    LogText(str);
}


// FUNCTION: EVNOVA 0x00470150
// MAC: _crashlog_print_pstr i386 0x000a4a44 ppc 0x000b0660
void crashlog_print_pstr(StringPtr pstr)
{
    char buf[256];

    if (!LogIsOpen())
        return;
    strncpy(buf, (char *)pstr, 255);
    PtoCstr((unsigned char *)buf);
    LogText(buf);
}

// FUNCTION: EVNOVA 0x004701b0
// MAC: _crashlog_print_mdy i386 0x000a4923 ppc 0x000b049c
void crashlog_print_mdy(DateTimeRec *dtr)
{
    char buf[48];

    if (!LogIsOpen())
        return;
    snprintf(buf, sizeof buf, "%02i/%02i/%i", dtr->month, dtr->day, dtr->year);
    LogText(buf);
}

// FUNCTION: EVNOVA 0x004701f0
// MAC: _crashlog_print_num i386 0x000a496d ppc 0x000b050c
void crashlog_print_num(int num)
{
    char buf[16];

    if (!LogIsOpen())
        return;
    snprintf(buf, sizeof buf, "%i", num);
    LogText(buf);
}

// FUNCTION: EVNOVA 0x00470220
// MAC: _crashlog_mission_bit_set i386 0x000a4ab9 ppc 0x000b06f0
void crashlog_mission_bit_set(char *str, char *pstr, short num, short num2, char *setString)
{
    char buf[256];
    std::string line;

    if (!LogIsOpen() || !setString)
        return;
    if (*setString)
        line = std::string("evaluating ncb set string '") + setString + "'";
    if (str && *str) {
        line += *setString ? " (" : "";
        line += str;
        if (pstr != NULL) {
            if (*pstr) {
                strcpy(buf, pstr);
                if (num)
                    PtoCstr((unsigned char *)buf);
                line += std::string(" ") + buf;
                if (num2 > 0)
                    line += " (" + std::to_string(num2) + ")";
            }
        }
        else if (num)
            line += " " + std::to_string(num);
        if (*setString)
            line += ")";
    }
    Log(line);
}

void crashlog(const char *fmt, ...)
{
    va_list args;

    if (!LogIsOpen())
        return;
    va_start(args, fmt);
    Log(TextV(fmt, args));
    va_end(args);
}

std::string LogPstr(const void *pstr)
{
    if (!LogIsOpen())
        return "";
    return FromPascalToNul((const unsigned char *)pstr);
}

