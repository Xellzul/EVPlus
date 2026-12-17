/*
 * crashlog.h — debug logging (win TU 0x00470000-0x004703d3).
 *
 * The log is only written when the user pre-creates the log file next to the
 * game: crashlog_open() first probes with PlatFileOpen(name, "r") and stays silent
 * if the file does not already exist.
 */
#ifndef CRASHLOG_H
#define CRASHLOG_H

#include <string>
#include "macport.h"

extern void crashlog_open(const char *name);                              /* 0x00470000 */
extern void crashlog_mission_bit_set(char *str, char *pstr, short num, short num2, char *setString); /* 0x00470220 */
extern void crashlog(const char *fmt, ...) __attribute__((format(printf, 1, 2))); /* one line, '\n' added */
/* Pascal string as C text for a "%s" argument; "" when the log is closed, so nothing is read */
extern std::string LogPstr(const void *pstr);

#endif /* CRASHLOG_H */
