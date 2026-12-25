/*
 * utils.h - Zaman ve log yardımcıları.
 */
#ifndef UTILS_H
#define UTILS_H

void zaman_hazirla(void);               /* program başında bir kez çağrılır */
double simdi(void);                     /* saniye cinsinden zaman */
void uyu_ms(int ms);

int log_ac(const char *dosya);          /* dosya NULL ise olaylar terminale yazılır */
void log_kapat(void);
void log_yaz(const char *bicim, ...);   /* olayı log'a yazar */
void duyur(const char *bicim, ...);     /* hem log'a hem terminale yazar */

#endif
