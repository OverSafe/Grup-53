/*
 * buffer.h - Sınırlı tampon ve semafor işlemleri.
 *
 * 1/0 döndüren işlemlerde 0, "beklemekten vazgeçildi" demektir. Bu iki durumda
 * olur: süre dolmuştur ya da iş parçacığı kilitlenmede kurban seçilmiştir.
 */
#ifndef BUFFER_H
#define BUFFER_H

#include "system.h"

int tampon_olustur(Tampon *t);
void tampon_sil(Tampon *t);

/* Kitaptaki wait() ve signal() işlemleri */
int bos_yer_bekle(IsParcacigi *ip, int t);      /* wait(empty) */
int veri_bekle(IsParcacigi *ip, int t);         /* wait(full)  */
int kilit_al(IsParcacigi *ip, int t);           /* wait(mutex) */
void kilit_birak(IsParcacigi *ip, int t);       /* signal(mutex) */
void semafor_artir(HANDLE s);                   /* signal(s) */

/* Kritik bölgenin içi: yalnızca t'nin kilidi eldeyken çağrılır */
int tampon_dolu(const Tampon *t);
int tampon_bos(const Tampon *t);
void tampona_ekle(IsParcacigi *ip, int t, int deger);
int tampondan_cikar(IsParcacigi *ip, int t);

/* Üretici ve tüketicinin tek adımda kullandığı işlemler */
int veri_koy(IsParcacigi *ip, int t, int deger);
int veri_al(IsParcacigi *ip, int t, int *deger);

#endif
