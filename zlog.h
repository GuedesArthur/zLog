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

#ifndef Z_LOG_H
#define Z_LOG_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stddef.h>
#include <stdarg.h>
#include <stdint.h>
#include <math.h>

#ifdef ZLOG_IMPLEMENTATION
#define zDECL static
#define zINIT(x)  = x
#else
#define zDECL extern
#define zINIT(x)
#endif

#ifndef Z_UTILS_H
#define MIN(a, b) ((a < b) ? (a) : (b))
#define MAX(a, b) ((a > b) ? (a) : (b))
#endif

enum {
    ZLOG_LOG     = 0x1,
    ZLOG_WARN    = 0x2,
    ZLOG_ERROR   = 0x4,
    ZLOG_FATAL   = 0x8,
    ZLOG_DEBUG   = 0x10,
    ZLOG_TRACE   = 0x20,
    ZLOG_VERBOSE = 0x40,
};

#ifndef ZLOG_ALERT
#define ZLOG_ALERT   (ZLOG_WARN | ZLOG_ERROR | ZLOG_FATAL)
#endif
#ifndef ZLOG_LOGLINE
#define ZLOG_LOGLINE (ZLOG_WARN | ZLOG_ERROR | ZLOG_FATAL | ZLOG_TRACE | ZLOG_DEBUG) 
#endif
#ifdef  ZLOG_NO_LINELOG
#define ZLOG_CALL_ARGS(n) n
#define ZLOG_DECL_ARGS uint8_t type
#define ZLOG_VCALL_ARGS type
#else
#define ZLOG_CALL_ARGS(n) n ,__FUNCTION__, __LINE__
#define ZLOG_DECL_ARGS uint8_t type, const char * func, const uint32_t line
#define ZLOG_VCALL_ARGS type, func, line
#endif
#ifndef ZLOG_TIME_FMT
#define ZLOG_TIME_FMT "%b %d %H:%M:%S"
#endif
#ifndef ZLOG_FILE_FMT
#define ZLOG_FILE_FMT "zlog_%y-%m-%d_%H-%M-%S.log"
#endif
zDECL void _zlog (ZLOG_DECL_ARGS, const char *, ...);
zDECL void _zvlog(ZLOG_DECL_ARGS, const char *, va_list);

#define zlog(...)        (_zlog(ZLOG_CALL_ARGS(0), ##__VA_ARGS__))
#define zlogWarn(...)    (_zlog(ZLOG_CALL_ARGS(1), ##__VA_ARGS__))
#define zlogError(...)   (_zlog(ZLOG_CALL_ARGS(2), ##__VA_ARGS__))
#define zlogFatal(...)   (_zlog(ZLOG_CALL_ARGS(3), ##__VA_ARGS__))
#define zlogDebug(...)   (_zlog(ZLOG_CALL_ARGS(4), ##__VA_ARGS__))
#define zlogTrace(...)   (_zlog(ZLOG_CALL_ARGS(5), ##__VA_ARGS__))
#define zlogVerbose(...) (_zlog(ZLOG_CALL_ARGS(6), ##__VA_ARGS__))
#define zlogType(t, ...) (_zlog(ZLOG_CALL_ARGS(t), ##__VA_ARGS__))
#define zvlogType(t, log, va) (_zvlog(ZLOG_CALL_ARGS(t), va))


zDECL void (*_zlogCallback)(const char *) zINIT(NULL);

#ifdef ZLOG_IMPLEMENTATION

#include <time.h>
#include <stdio.h>
#include <string.h>


#ifndef ZLOG_LINE_MAXLENGTH
#define ZLOG_LINE_MAXLENGTH 512
#endif

#ifndef ZLOG_SEP
#define ZLOG_SEP "`"
#endif

#if ZLOG_SYSLOG == 1
#include <syslog.h>
#endif

void _zlog(ZLOG_DECL_ARGS, const char * str, ...)
{
    va_list args;
    va_start(args, str);
    _zvlog(ZLOG_VCALL_ARGS, str, args);
    va_end(args);
}

void _zvlog(ZLOG_DECL_ARGS, const char * str, va_list args)
{
    const time_t now = time(NULL);
    const struct tm * tpnow = localtime(&now);

    char buff[ZLOG_LINE_MAXLENGTH];
    char * it = buff;

    type = MIN(type, 7);

#ifdef ZLOG_FILE_FMT
    static FILE * file = NULL;
    if(!file) // Lazily creates file
    {
        strftime(buff, 256, ZLOG_FILE_FMT, tpnow);
        file = fopen(buff, "a+");
        zlogVerbose("\nzLog v0.1 - by Arthur N. Guedes @ZillaStudios <o0|\n\nLog file created! %s\n", buff);
    }
#endif
#if    ZLOG_ANSI_COLOR != 0
    static const char * tbAnsiEsc[] = { "0", "93", "91;1", "91;1;5;7", "2", "37;2", "2;3", "95;3;5;7"};
    it += sprintf(it, "\x1b[%sm\x1f",
        tbAnsiEsc[(*str == '\0' && type == ZLOG_TRACE) ? 7 : type]);
#endif

    const char * fileBegin = it;

#ifdef ZLOG_TIME_FMT
    it += strftime(it, 32, ZLOG_TIME_FMT ZLOG_SEP, tpnow);
#endif
#if    ZLOG_SYSLOG == 1
    const char * syslogBegin = it; // Syslog begins after TimeFMT, as it already has timestamp
#endif

    static const char * tbTypes[] = { "  LOG  ", "WARNING", " ERROR ", " FATAL ",
                                      " DEBUG ", " TRACE ", "VERBOSE", "  (!)  "};
    it += sprintf (it, "%s" ZLOG_SEP " ", tbTypes[type]);
    it += vsprintf(it, str, args);

#ifdef ZLOG_LOGLINE
    if((1 << type) & ZLOG_LOGLINE)
        it += sprintf(it, ZLOG_SEP "%s@L%u", func, line);
#endif
#ifdef ZLOG_FILE_FMT
    fprintf(file, "%s\n", fileBegin);
#endif
#if    ZLOG_SYSLOG == 1
    static const uint8_t tbSyslogPri[] = { 6, 5, 3, 2, 7, 7, 7, 7 };
    syslog(tbSyslogPri[type], "%s", syslogBegin);
#endif

    if(_zlogCallback)
        _zlogCallback(fileBegin);

#if ZLOG_ANSI_COLOR != 0
    it += sprintf(it, "\x1b[0m");
#endif
#ifdef ZLOG_ALERT
    if((1 << type) & ZLOG_ALERT)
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

#endif
