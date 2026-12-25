/*
 * deadlock.h - Kilitlenme tespiti.
 *
 * Her kilidin sahibi ve her iş parçacığının ne beklediği bir tabloda tutulur.
 * Dedektör iş parçacığı bu tablodan bekleme grafını (wait-for graph) çıkarır.
 */
#ifndef DEADLOCK_H
#define DEADLOCK_H

#include <windows.h>

typedef enum { CALISIYOR, KILIT_BEKLIYOR, YER_BEKLIYOR, VERI_BEKLIYOR } Durum;

void tablo_hazirla(void);

/* Tabloyu güncelleyen işlemler (buffer.c çağırır) */
void durum_bekliyor(int ip, Durum durum, int tampon);
void durum_calisiyor(int ip);
void kilit_alindi(int ip, int tampon);
void kilit_birakildi(int tampon);

/* Kurban seçilen iş parçacığı bekleyişten vazgeçer ve kilidini bırakır */
int kurban_mi(int ip);
void kurban_bitti(int ip);

DWORD WINAPI dedektor(LPVOID arg);  /* her 100 ms'de bir tarama yapan iş parçacığı */
int kilitlenme_sayisi(void);

#endif
