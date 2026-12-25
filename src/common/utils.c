/*
 * utils.c - Zaman ve log yardımcıları.
 */
#include "common/utils.h"

#include <stdarg.h>
#include <stdio.h>
#include <unistd.h>

static FILE *log_dosyasi = NULL;    /* NULL ise olaylar terminale yazılır */
static double baslangic;

double simdi(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec + t.tv_nsec / 1e9;
}

void uyu_ms(int ms)
{
    usleep(ms * 1000);
}

struct timespec ms_sonra(int ms)
{
    struct timespec t;
    clock_gettime(CLOCK_REALTIME, &t);
    t.tv_nsec += ms * 1000000L;
    if (t.tv_nsec >= 1000000000L) {
        t.tv_sec++;
        t.tv_nsec -= 1000000000L;
    }
    return t;
}

int log_ac(const char *dosya)
{
    baslangic = simdi();
    if (dosya == NULL)
        return 1;
    log_dosyasi = fopen(dosya, "w");
    return log_dosyasi != NULL;
}

void log_kapat(void)
{
    if (log_dosyasi)
        fclose(log_dosyasi);
}

/* Satır önce diziye hazırlanır, sonra tek fprintf ile yazılır. Böylece farklı
 * iş parçacıklarının satırları birbirine karışmaz. */
void log_yaz(const char *bicim, ...)
{
    char satir[512];
    va_list arg;
    va_start(arg, bicim);
    vsnprintf(satir, sizeof satir, bicim, arg);
    va_end(arg);
    fprintf(log_dosyasi ? log_dosyasi : stdout, "[%7.3f] %s\n", simdi() - baslangic, satir);
}

void duyur(const char *bicim, ...)
{
    char satir[512];
    va_list arg;
    va_start(arg, bicim);
    vsnprintf(satir, sizeof satir, bicim, arg);
    va_end(arg);
    double zaman = simdi() - baslangic;
    printf("[%7.3f] %s\n", zaman, satir);
    if (log_dosyasi)
        fprintf(log_dosyasi, "[%7.3f] %s\n", zaman, satir);
}
