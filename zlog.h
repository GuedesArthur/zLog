/*     *     *     *     *     *     *     *     *     *     *
    *     *     *     *     *     *     *     *     *     *
 *     *     *     *     *     *     *     *     *     *     *
    zLog v0.1   *     *     *     *     *     *     *     *
  * ---------------------------------------------------*   _______________
  | Simple and easy-to-use, extensible Logger library. |  | Log your code |
  |                                                   _  /|____kiddos!____|
  | As always, no AI/LLM used!                    § <ô0|
  |                              - Arthur N.G.    U>==|/7>
  *----------||------------||------------||--------   /|
 ____________||____________||____________||________   _|7

 */

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#ifdef ZLOG_IMPLEMENTATION
#define zDECL static
#define zINIT(x)  = x
#else
#define zDECL extern
#define zINIT(x)
#endif

#include <stddef.h>
#include <stdarg.h>
#include <stdint.h>

zDECL void _zlog(uint8_t, const char *, const uint32_t, const char *, ...);

#define zlog(...)        (_zlog(0, __FUNCTION__, __LINE__, ##__VA_ARGS__))
#define zlogWarn(...)    (_zlog(1, __FUNCTION__, __LINE__, ##__VA_ARGS__))
#define zlogError(...)   (_zlog(2, __FUNCTION__, __LINE__, ##__VA_ARGS__))
#define zlogFatal(...)   (_zlog(3, __FUNCTION__, __LINE__, ##__VA_ARGS__))
#define zlogDebug(...)   (_zlog(4, __FUNCTION__, __LINE__, ##__VA_ARGS__))
#define zlogTrace(...)   (_zlog(5, __FUNCTION__, __LINE__, ##__VA_ARGS__))
#define zlogVerbose(...) (_zlog(6, __FUNCTION__, __LINE__, ##__VA_ARGS__))
#define zlogType(t, ...) (_zlog(t, __FUNCTION__, __LINE__, ##__VA_ARGS__))

enum { ZLOG_LOG, ZLOG_WARN, ZLOG_ERROR, ZLOG_FATAL, ZLOG_DEBUG, ZLOG_TRACE, ZLOG_VERBOSE };

zDECL void (*_zlogCallback)(const char *) zINIT(NULL);

#ifdef ZLOG_IMPLEMENTATION

#include <time.h>
#include <stdio.h>
#include <string.h>

#ifndef ZLOG_TIME_FMT
#define ZLOG_TIME_FMT "%b %d %H:%M:%S"
#endif

#ifndef ZLOG_FILE_FMT
#define ZLOG_FILE_FMT "zlog_%y-%m-%d_%H-%M-%S.log"
#endif

#ifndef ZLOG_LINE_MAXLENGTH
#define ZLOG_LINE_MAXLENGTH 512
#endif

#ifndef ZLOG_ANSI_COLOR
#define ZLOG_ANSI_COLOR 1
#endif

#ifndef ZLOG_ALERT_ON_ERRORS 
#define ZLOG_ALERT_ON_ERRORS 1
#endif

#ifndef ZLOG_ALERT_ON_WARNINGS
#define ZLOG_ALERT_ON_WARNINGS 1
#endif

#ifndef ZLOG_SYSLOG
#define ZLOG_SYSLOG 1
#endif

#ifndef ZLOG_SEP
#define ZLOG_SEP "`"
#endif

#ifndef ZLOG_USE_FILE
#define ZLOG_USE_FILE 1
#endif

#if ZLOG_SYSLOG == 1
#include <syslog.h>
#endif

#if ZLOG_ALERT_ON_WARNINGS == 1
static const uint8_t alertFlag = 0x8E; 
#elif ZLOG_ALERT_ON_ERRORS == 1
static const uint8_t alertFlag = 0xC; 
#endif

void _zlog(uint8_t type, const char * func, const uint32_t line, const char * str, ...)
{
    static FILE * file = NULL;
    const static uint8_t skipLineLog = ZLOG_LOG | ZLOG_DEBUG | ZLOG_VERBOSE;

    char buff[ZLOG_LINE_MAXLENGTH];
    char * it = buff;
    char * fileIt;

    type = (type > 7) ? 7 : type;
    time_t now = time(NULL);
    struct tm * tpnow = localtime(&now);
    va_list args;

#if ZLOG_USE_FILE == 1
    if(!file)
    {
        char fname[128];
        strftime(fname, 128, ZLOG_FILE_FMT, tpnow);
        file = fopen(fname, "a+");
    }
#endif

#if ZLOG_ANSI_COLOR != 0
    static const char * tbAnsiEsc [] = { "0", "93", "91;1", "91;1;5;7", "2", "37;2", "2;3", "95;3;5;7"};
    const char * color = tbAnsiEsc[type];
    if(type == ZLOG_TRACE && !*str)
        color = tbAnsiEsc[7];
    it += sprintf (it, "\x1b[%sm\x1f", color);
#endif

    fileIt = it;
    it += strftime(it, 32, ZLOG_TIME_FMT ZLOG_SEP, tpnow);

#if ZLOG_SYSLOG == 1
    char * syslogIt = it;
#endif

    static const char * tbPrefixes[] = { "  LOG  ", "WARNING", " ERROR ", " FATAL ", " DEBUG ", " TRACE ", "VERBOSE", "  (!)  "};
    it += sprintf (it, "%s" ZLOG_SEP " ", tbPrefixes[type]);

    va_start(args, str);
    it += vsprintf(it, str, args);
    va_end(args);
    it += sprintf(it, " " ZLOG_SEP);
    if((type & skipLineLog) == 0)
        it += sprintf (it, "%s@L%u", func, line);
    it += sprintf(it, ZLOG_SEP);

#if ZLOG_SYSLOG == 1
    static uint8_t tbToSyslogPri[] = { 6, 5, 3, 2, 7, 7, 7, 7 };
    syslog(tbToSyslogPri[type], "%s", syslogIt);
#endif

#if ZLOG_USE_FILE == 1
    fprintf(file, "%s\n", fileIt);
#endif

    if(_zlogCallback)
        _zlogCallback(fileIt);

#if ZLOG_ANSI_COLOR != 0
    it += sprintf (it, "\x1b[0m");
#endif

#if (ZLOG_ALERT_ON_ERRORS == 1) || (ZLOG_ALERT_ON_WARNINGS == 1)
    if((1 << type) & alertFlag)
        it += sprintf(it, "%c", '\a');
#endif

    printf("%s\n", buff);
}

#endif
#undef zDECL
#undef zINIT

#ifdef __cplusplus
}
#endif