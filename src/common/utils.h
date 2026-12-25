/*
 * utils.h - Zaman ve log yardımcıları.
 */
#ifndef UTILS_H
#define UTILS_H

#include <time.h>

double simdi(void);                     /* saniye cinsinden zaman */
void uyu_ms(int ms);
struct timespec ms_sonra(int ms);       /* sem_timedwait için bitiş zamanı */

int log_ac(const char *dosya);          /* dosya NULL ise olaylar terminale yazılır */
void log_kapat(void);
void log_yaz(const char *bicim, ...);   /* olayı log'a yazar */
void duyur(const char *bicim, ...);     /* hem log'a hem terminale yazar */

#endif
