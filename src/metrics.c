/*
 * metrics.c - Çalışma sonunda ölçümlerin hesaplanıp yazılması.
 * Bütün iş parçacıkları bittikten sonra çağrılır, o yüzden kilit gerekmez.
 */
#include "metrics.h"
#include "deadlock.h"
#include "system.h"

#include <stdio.h>
#include <windows.h>

/* FILETIME, zamanı 100 nanosaniyelik adımlarla iki parça halinde tutar */
static double saniyeye_cevir(FILETIME t)
{
    ULARGE_INTEGER u;
    u.LowPart = t.dwLowDateTime;
    u.HighPart = t.dwHighDateTime;
    return u.QuadPart / 1e7;
}

/* Programın kullandığı işlemci zamanı (sn) */
static double cpu_zamani(void)
{
    FILETIME baslama, bitis, cekirdek, kullanici;
    GetProcessTimes(GetCurrentProcess(), &baslama, &bitis, &cekirdek, &kullanici);
    return saniyeye_cevir(cekirdek) + saniyeye_cevir(kullanici);
}

int ozet_yaz(double sure)
{
    long uretilen = 0, cikan = 0, islem = 0, bekleme = 0;
    double kilit = 0, tampon = 0;
    int tutarli = 1;

    printf("\n===== ÖZET (%.1f sn) =====\n", sure);
    for (int i = 0; i < ip_sayisi; i++) {
        IsParcacigi *ip = &ipler[i];
        printf("%-4s eklediği: %6ld  aldığı: %6ld  bekleme: %6ld kez, kilit %7.2f sn, tampon %7.2f sn\n",
               ip->ad, ip->eklenen, ip->alinan, ip->bekleme_sayisi,
               ip->kilit_bekleme, ip->tampon_bekleme);
        if (ip->giris == YOK)
            uretilen += ip->eklenen;        /* üretici */
        if (ip->cikis == YOK)
            cikan += ip->alinan;            /* düz tüketici: öğe sistemden çıkar */
        islem += ip->eklenen + ip->alinan;
        bekleme += ip->bekleme_sayisi;
        kilit += ip->kilit_bekleme;
        tampon += ip->tampon_bekleme;
    }

    /* Yarış durumu denetimi: iş parçacıklarının kendi sayaçlarına göre tamponda
     * kalması gereken öğe sayısı, ortak sayac değişkenine eşit olmalıdır. */
    for (int t = 0; t < tampon_sayisi; t++) {
        long kalan = 0;
        for (int i = 0; i < ip_sayisi; i++) {
            if (ipler[i].cikis == t) kalan += ipler[i].eklenen;
            if (ipler[i].giris == t) kalan -= ipler[i].alinan;
        }
        if (kalan != tamponlar[t].sayac)
            tutarli = 0;
        printf("Tampon %s: olması gereken %ld, kalan %d öğe; kilit çekişmesi %%%.1f\n",
               tamponlar[t].ad, kalan, tamponlar[t].sayac,
               tamponlar[t].kilit_istek
                   ? 100.0 * tamponlar[t].kilit_dolu / tamponlar[t].kilit_istek : 0);
    }

    printf("Üretim            : %.1f öğe/sn\n", uretilen / sure);
    printf("Verim             : %.1f öğe/sn (sistemden çıkan)\n", cikan / sure);
    printf("Ortalama bekleme  : %.2f ms (ekleme/alma başına)\n",
           islem ? (kilit + tampon) * 1000 / islem : 0);
    printf("Toplam bloke süre : %.1f sn (kilit %.1f, tampon %.1f), %ld bekleme\n",
           kilit + tampon, kilit, tampon, bekleme);
    printf("Bloke oranı       : %%%.1f\n", 100 * (kilit + tampon) / (sure * ip_sayisi));
    printf("CPU kullanımı     : %%%.1f\n", 100 * cpu_zamani() / sure);
    printf("Kilitlenme        : %d (dakikada %.1f)\n",
           kilitlenme_sayisi(), kilitlenme_sayisi() * 60 / sure);
    printf("Öğe sayısı        : %s\n", tutarli ? "tutarlı" : "HATALI");
    return tutarli;
}
