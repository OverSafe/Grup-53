/*
 * config.c - Yapılandırma dosyası okuyucu.
 *
 * Tanınan satırlar ("//" sonrası açıklamadır):
 *   A[22]        A tamponunun boyutu
 *   t:20         çalışma süresi (sn)
 *   P1>A         P1, A'ya yazan üretici
 *   A>C1         C1, A'dan okuyan tüketici
 *   B>C3>A       C3, B'den okuyup A'ya yazan tüketici (aktarıcı)
 *   P1:2         P1'in süresi (ms)
 *   mod:guvensiz aktarıcılar iki kilidi iç içe alsın (Deney 3 için)
 *
 * Bir isim kullanılmadan önce tanımlanmış olmalıdır: önce tamponlar, sonra
 * bağlantılar, sonra süreler.
 */
#include "config.h"
#include "system.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

static int satir_no;

static int hata(const char *mesaj, const char *ayrinti)
{
    fprintf(stderr, "Yapılandırma hatası (satır %d): %s %s\n", satir_no, mesaj, ayrinti);
    return 0;
}

/* Tek bir satıra ait olmayan hatalar için */
static int eksik(const char *mesaj, const char *ayrinti)
{
    fprintf(stderr, "Yapılandırma eksik: %s %s\n", mesaj, ayrinti);
    return 0;
}

static int tampon_bul(const char *ad)
{
    for (int i = 0; i < tampon_sayisi; i++)
        if (strcmp(tamponlar[i].ad, ad) == 0)
            return i;
    return YOK;
}

static int ip_bul(const char *ad)
{
    for (int i = 0; i < ip_sayisi; i++)
        if (strcmp(ipler[i].ad, ad) == 0)
            return i;
    return YOK;
}

/* Açıklamayı ve bütün boşlukları siler: "P1 > A // not" -> "P1>A" */
static void temizle(char *s)
{
    char *aciklama = strstr(s, "//");
    if (aciklama)
        *aciklama = '\0';
    char *hedef = s;
    for (; *s; s++)
        if (!isspace((unsigned char)*s))
            *hedef++ = *s;
    *hedef = '\0';
}

/* A[22] */
static int tampon_satiri(const char *s)
{
    char ad[AD_UZUNLUK], fazla;
    int boyut;
    if (sscanf(s, "%15[^[][%d]%c", ad, &boyut, &fazla) != 2 || s[strlen(s) - 1] != ']')
        return hata("tampon satırı anlaşılamadı:", s);
    if (boyut < 1 || boyut > 10000)
        return hata("tampon boyutu 1-10000 arasında olmalı:", s);
    if (tampon_bul(ad) != YOK)
        return hata("tampon iki kez tanımlanmış:", ad);
    if (tampon_sayisi == MAX_TAMPON)
        return hata("çok fazla tampon var:", ad);
    strcpy(tamponlar[tampon_sayisi].ad, ad);
    tamponlar[tampon_sayisi].boyut = boyut;
    tampon_sayisi++;
    return 1;
}

/* P1>A, A>C1 veya B>C3>A */
static int baglanti_satiri(const char *s)
{
    char x[AD_UZUNLUK], y[AD_UZUNLUK], z[AD_UZUNLUK], fazla;
    const char *ad;
    int giris = YOK, cikis = YOK;

    if (sscanf(s, "%15[^>]>%15[^>]>%15[^>]%c", x, y, z, &fazla) == 3) {
        ad = y;                             /* B>C3>A */
        giris = tampon_bul(x);
        cikis = tampon_bul(z);
        if (giris == YOK || cikis == YOK)
            return hata("tanımsız tampon:", s);
        if (giris == cikis)
            return hata("giriş ve çıkış tamponu aynı olamaz:", s);
    } else if (sscanf(s, "%15[^>]>%15[^>]%c", x, y, &fazla) == 2) {
        giris = tampon_bul(x);
        if (giris != YOK) {
            ad = y;                         /* A>C1 */
        } else {
            ad = x;                         /* P1>A */
            cikis = tampon_bul(y);
            if (cikis == YOK)
                return hata("tanımsız tampon:", s);
        }
    } else {
        return hata("bağlantı satırı anlaşılamadı:", s);
    }
    if (ip_bul(ad) != YOK || tampon_bul(ad) != YOK)
        return hata("isim iki kez kullanılmış:", ad);
    if (ip_sayisi == MAX_IP)
        return hata("çok fazla iş parçacığı var:", ad);

    IsParcacigi *ip = &ipler[ip_sayisi];
    strcpy(ip->ad, ad);
    ip->no = ip_sayisi++;
    ip->giris = giris;
    ip->cikis = cikis;
    ip->sure_ms = YOK;                      /* süresi henüz okunmadı */
    return 1;
}

/* t:20, P1:2 veya mod:guvensiz */
static int ayar_satiri(const char *s)
{
    char ad[AD_UZUNLUK], fazla;
    int deger;
    if (strcmp(s, "mod:guvensiz") == 0) {
        guvensiz_mod = 1;
        return 1;
    }
    if (sscanf(s, "%15[^:]:%d%c", ad, &deger, &fazla) != 2)
        return hata("ayar satırı anlaşılamadı:", s);
    if (deger < 0 || deger > 100000)
        return hata("süre 0-100000 arasında olmalı:", s);
    if (strcmp(ad, "t") == 0) {
        calisma_suresi = deger;
        return 1;
    }
    int i = ip_bul(ad);
    if (i == YOK)
        return hata("tanımsız iş parçacığı:", ad);
    ipler[i].sure_ms = deger;
    return 1;
}

int yapilandirma_oku(const char *dosya)
{
    FILE *f = fopen(dosya, "r");
    if (!f) {
        fprintf(stderr, "Yapılandırma dosyası açılamadı: %s\n", dosya);
        return 0;
    }
    char s[256];
    int tamam = 1;
    satir_no = 0;
    while (tamam && fgets(s, sizeof s, f)) {
        satir_no++;
        temizle(s);
        if (s[0] == '\0')
            continue;                       /* boş satır */
        if (strchr(s, '['))
            tamam = tampon_satiri(s);
        else if (strchr(s, '>'))
            tamam = baglanti_satiri(s);
        else if (strchr(s, ':'))
            tamam = ayar_satiri(s);
        else
            tamam = hata("satır anlaşılamadı:", s);
    }
    fclose(f);
    if (!tamam)
        return 0;

    /* Eksik kalan bir şey var mı? */
    if (calisma_suresi < 1)
        return eksik("çalışma süresi verilmemiş", "(t:20 gibi)");
    if (ip_sayisi < 3)
        return eksik("en az 3 iş parçacığı olmalı", "");
    for (int i = 0; i < ip_sayisi; i++)
        if (ipler[i].sure_ms == YOK)
            return eksik("süresi verilmemiş iş parçacığı:", ipler[i].ad);
    return 1;
}
