/*
 * utils.c - Zaman ve log yardımcıları.
 */
#include "common/utils.h"

#include <stdarg.h>
#include <stdio.h>
#include <windows.h>
#include <mmsystem.h>     /* timeBeginPeriod */

static FILE *log_dosyasi = NULL;    /* NULL ise olaylar terminale yazılır */
static double baslangic;

/* Windows'ta Sleep normalde yaklaşık 15 ms adımlarla çalışır. Deneylerde 10 ms
 * beklememiz gerektiği için zamanlayıcının adımını 1 ms'ye indiriyoruz. */
void zaman_hazirla(void)
{
    timeBeginPeriod(1);
}

double simdi(void)
{
    LARGE_INTEGER sayac, frekans;
    QueryPerformanceCounter(&sayac);
    QueryPerformanceFrequency(&frekans);
    return (double)sayac.QuadPart / frekans.QuadPart;
}

void uyu_ms(int ms)
{
    Sleep(ms);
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

/* Satır önce diziye hazırlanır, sonra tek seferde yazılır. Böylece farklı
 * iş parçacıklarının satırları birbirine karışmaz. */
void log_yaz(const char *bicim, ...)
{
    char satir[512];
    va_list arg;
    va_start(arg, bicim);
    vsnprintf(satir, sizeof satir, bicim, arg);
    va_end(arg);
    double zaman = simdi() - baslangic;
    if (log_dosyasi) {
        fprintf(log_dosyasi, "[%7.3f] %s\n", zaman, satir);
    } else {
        printf("[%7.3f] %s\n", zaman, satir);
        fflush(stdout);
    }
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
    fflush(stdout);
    if (log_dosyasi)
        fprintf(log_dosyasi, "[%7.3f] %s\n", zaman, satir);
}
