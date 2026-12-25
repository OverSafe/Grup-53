/*
 * buffer.c - Sınırlı tamponun gerçekleştirimi.
 *
 * Klasik sınırlı tampon çözümü kullanılır:
 *
 *      Üretici                 Tüketici
 *      wait(empty)             wait(full)
 *      wait(mutex)             wait(mutex)
 *        tampona ekle            tampondan çıkar
 *      signal(mutex)           signal(mutex)
 *      signal(full)            signal(empty)
 */
#include "buffer.h"
#include "common/utils.h"
#include "deadlock.h"

#include <stdio.h>
#include <stdlib.h>

#define BEKLEME_DILIMI 20   /* ms: beklerken bayraklara bakma aralığı */

int tampon_olustur(Tampon *t)
{
    t->veri = malloc(t->boyut * sizeof(int));
    if (!t->veri)
        return 0;
    t->in = t->out = t->sayac = 0;
    /* CreateSemaphore(güvenlik, başlangıç değeri, en büyük değer, isim) */
    t->mutex = CreateSemaphore(NULL, 1, 1, NULL);
    t->empty = CreateSemaphore(NULL, t->boyut, t->boyut, NULL);
    t->full = CreateSemaphore(NULL, 0, t->boyut, NULL);
    return t->mutex && t->empty && t->full;
}

void tampon_sil(Tampon *t)
{
    CloseHandle(t->mutex);
    CloseHandle(t->empty);
    CloseHandle(t->full);
    free(t->veri);
}

/*
 * wait(s) işlemi. Süresiz (INFINITE) beklense kilitlenen bir iş parçacığı sonsuza
 * kadar beklerdi. Bu yüzden 20 ms'lik parçalar halinde beklenir ve her parçanın
 * sonunda "süre doldu mu, kurban seçildim mi" diye bakılır. Semafor bu arada
 * serbest kalırsa iş parçacığı hemen uyanır, 20 ms'nin dolması beklenmez.
 */
static int semafor_bekle(IsParcacigi *ip, HANDLE s)
{
    while (calisiyor && !kurban_mi(ip->no)) {
        if (WaitForSingleObject(s, BEKLEME_DILIMI) == WAIT_OBJECT_0)
            return 1;
    }
    return 0;
}

/* signal(s) işlemi: semaforun değerini 1 artırır */
void semafor_artir(HANDLE s)
{
    ReleaseSemaphore(s, 1, NULL);
}

/* empty ve full için ortak bekleme */
static int tampon_bekle(IsParcacigi *ip, int t, HANDLE s, Durum durum, const char *neden)
{
    if (WaitForSingleObject(s, 0) == WAIT_OBJECT_0)
        return 1;                   /* süre 0: beklemeye gerek kalmadı */

    double bas = simdi();
    log_yaz("%s, %s tamponu %s olduğu için bekliyor", ip->ad, tamponlar[t].ad, neden);
    durum_bekliyor(ip->no, durum, t);
    int sonuc = semafor_bekle(ip, s);
    durum_calisiyor(ip->no);
    ip->tampon_bekleme += simdi() - bas;
    ip->bekleme_sayisi++;
    return sonuc;
}

int bos_yer_bekle(IsParcacigi *ip, int t)
{
    return tampon_bekle(ip, t, tamponlar[t].empty, YER_BEKLIYOR, "dolu");
}

int veri_bekle(IsParcacigi *ip, int t)
{
    return tampon_bekle(ip, t, tamponlar[t].full, VERI_BEKLIYOR, "boş");
}

int kilit_al(IsParcacigi *ip, int t)
{
    Tampon *tp = &tamponlar[t];
    int doluydu = WaitForSingleObject(tp->mutex, 0) != WAIT_OBJECT_0;

    if (doluydu) {                  /* kilit başkasında: çekişme var */
        double bas = simdi();
        log_yaz("%s, %s kilidini bekliyor", ip->ad, tp->ad);
        durum_bekliyor(ip->no, KILIT_BEKLIYOR, t);
        int sonuc = semafor_bekle(ip, tp->mutex);
        ip->kilit_bekleme += simdi() - bas;
        ip->bekleme_sayisi++;
        if (!sonuc) {
            durum_calisiyor(ip->no);
            return 0;
        }
    }
    kilit_alindi(ip->no, t);        /* dedektörün tablosuna sahibini yaz */
    tp->kilit_istek++;
    tp->kilit_dolu += doluydu;
    log_yaz("%s, %s kilidini aldı", ip->ad, tp->ad);
    return 1;
}

void kilit_birak(IsParcacigi *ip, int t)
{
    log_yaz("%s, %s kilidini bıraktı", ip->ad, tamponlar[t].ad);
    /* Önce tablodan silinir, sonra bırakılır. Tersi olsaydı kilidi alan yeni
     * sahibin kaydını silebilirdik. */
    kilit_birakildi(t);
    semafor_artir(tamponlar[t].mutex);
}

int tampon_dolu(const Tampon *t) { return t->sayac == t->boyut; }
int tampon_bos(const Tampon *t)  { return t->sayac == 0; }

void tampona_ekle(IsParcacigi *ip, int t, int deger)
{
    Tampon *tp = &tamponlar[t];
    if (tampon_dolu(tp)) {          /* semaforlar doğruysa buraya hiç girilmez */
        fprintf(stderr, "HATA: dolu tampona ekleme yapıldı (%s)\n", tp->ad);
        exit(1);
    }
    tp->veri[tp->in] = deger;
    tp->in = (tp->in + 1) % tp->boyut;
    tp->sayac++;
    ip->eklenen++;
    log_yaz("%s, %d öğesini üretti ve %s tamponuna ekledi (%d/%d)",
            ip->ad, deger, tp->ad, tp->sayac, tp->boyut);
}

int tampondan_cikar(IsParcacigi *ip, int t)
{
    Tampon *tp = &tamponlar[t];
    if (tampon_bos(tp)) {           /* semaforlar doğruysa buraya hiç girilmez */
        fprintf(stderr, "HATA: boş tampondan okuma yapıldı (%s)\n", tp->ad);
        exit(1);
    }
    int deger = tp->veri[tp->out];
    tp->out = (tp->out + 1) % tp->boyut;
    tp->sayac--;
    ip->alinan++;
    log_yaz("%s, %d öğesini %s tamponundan alıp tüketti (%d/%d)",
            ip->ad, deger, tp->ad, tp->sayac, tp->boyut);
    return deger;
}

int veri_koy(IsParcacigi *ip, int t, int deger)
{
    if (!bos_yer_bekle(ip, t))              /* wait(empty) */
        return 0;
    if (!kilit_al(ip, t)) {                 /* wait(mutex) */
        semafor_artir(tamponlar[t].empty);      /* ayırdığı yeri geri ver */
        return 0;
    }
    tampona_ekle(ip, t, deger);             /* kritik bölge */
    kilit_birak(ip, t);                     /* signal(mutex) */
    semafor_artir(tamponlar[t].full);           /* signal(full) */
    return 1;
}

int veri_al(IsParcacigi *ip, int t, int *deger)
{
    if (!veri_bekle(ip, t))                 /* wait(full) */
        return 0;
    if (!kilit_al(ip, t)) {                 /* wait(mutex) */
        semafor_artir(tamponlar[t].full);       /* ayırdığı öğeyi geri ver */
        return 0;
    }
    *deger = tampondan_cikar(ip, t);        /* kritik bölge */
    kilit_birak(ip, t);                     /* signal(mutex) */
    semafor_artir(tamponlar[t].empty);          /* signal(empty) */
    return 1;
}
