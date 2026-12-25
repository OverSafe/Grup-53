/*
 * deadlock.c - Bekleme grafı ile kilitlenme tespiti ve kurtarma.
 *
 * Her kilitten bir tane olduğu için (single instance) bekleme grafındaki bir
 * döngü kesin olarak kilitlenme demektir. Bir iş parçacığı aynı anda en fazla
 * bir kilit bekleyebilir; yani graftaki her düğümden en fazla bir ok çıkar.
 * Bu yüzden döngüyü bulmak için okları sırayla izlemek yeterlidir.
 */
#include "deadlock.h"
#include "common/utils.h"
#include "system.h"

#include <stdio.h>
#include <string.h>

#define TARAMA_ARALIGI 100      /* ms */
#define UZUN_BEKLEME   2.0      /* sn: bundan uzun bekleyen için uyarı verilir */

/* Tablo. Bütün alanlar tablo_kilidi ile korunur. */
static CRITICAL_SECTION tablo_kilidi;
static int sahip[MAX_TAMPON];           /* kilidi tutan iş parçacığı ya da YOK */
static Durum durumlar[MAX_IP];
static int beklenen[MAX_IP];            /* beklediği tampon */
static double bekleme_basi[MAX_IP];     /* beklemeye başladığı an */
static int uyarildi[MAX_IP];            /* uzun bekleme uyarısı verildi mi */
static int kurban[MAX_IP];
static int kurban_sayisi[MAX_IP];       /* şimdiye kadar kaç kez kurban seçildi */
static int toplam_kilitlenme;

void tablo_hazirla(void)
{
    InitializeCriticalSection(&tablo_kilidi);
    for (int t = 0; t < MAX_TAMPON; t++)
        sahip[t] = YOK;
}

/* ---- Tabloyu güncelleyen işlemler ---- */

void durum_bekliyor(int ip, Durum durum, int tampon)
{
    EnterCriticalSection(&tablo_kilidi);
    durumlar[ip] = durum;
    beklenen[ip] = tampon;
    bekleme_basi[ip] = simdi();
    uyarildi[ip] = 0;
    LeaveCriticalSection(&tablo_kilidi);
}

void durum_calisiyor(int ip)
{
    EnterCriticalSection(&tablo_kilidi);
    durumlar[ip] = CALISIYOR;
    LeaveCriticalSection(&tablo_kilidi);
}

void kilit_alindi(int ip, int tampon)
{
    EnterCriticalSection(&tablo_kilidi);
    durumlar[ip] = CALISIYOR;
    sahip[tampon] = ip;
    LeaveCriticalSection(&tablo_kilidi);
}

void kilit_birakildi(int tampon)
{
    EnterCriticalSection(&tablo_kilidi);
    sahip[tampon] = YOK;
    LeaveCriticalSection(&tablo_kilidi);
}

int kurban_mi(int ip)
{
    EnterCriticalSection(&tablo_kilidi);
    int sonuc = kurban[ip];
    LeaveCriticalSection(&tablo_kilidi);
    return sonuc;
}

void kurban_bitti(int ip)
{
    EnterCriticalSection(&tablo_kilidi);
    kurban[ip] = 0;
    LeaveCriticalSection(&tablo_kilidi);
}

int kilitlenme_sayisi(void)
{
    EnterCriticalSection(&tablo_kilidi);
    int sonuc = toplam_kilitlenme;
    LeaveCriticalSection(&tablo_kilidi);
    return sonuc;
}

/* ---- Tespit: buradan sonrası tablo_kilidi alınmışken çalışır ---- */

/* Bekleme grafındaki ok: i'nin beklediği kilit kimde? */
static int kimi_bekliyor(int i)
{
    return durumlar[i] == KILIT_BEKLIYOR ? sahip[beklenen[i]] : YOK;
}

/* bas'tan başlayıp okları izler. Yeniden bas'a dönülürse döngü vardır;
 * döngüdekiler diziye yazılır ve sayıları döndürülür. Döngü yoksa 0. */
static int dongu_bul(int bas, int dongu[])
{
    int n = 0, i = bas;
    do {
        dongu[n++] = i;
        i = kimi_bekliyor(i);
    } while (i != YOK && i != bas && n < ip_sayisi);
    return i == bas ? n : 0;
}

/* Döngüyü ve her kilidin önünde bekleyenleri ekrana yazar */
static void kilitlenmeyi_yaz(const int dongu[], int n)
{
    duyur("*** KİLİTLENME %d: döngüsel bekleme bulundu ***", toplam_kilitlenme);
    for (int k = 0; k < n; k++) {
        int i = dongu[k];
        duyur("    %s, %s kilidini bekliyor; bu kilit %s'de",
              ipler[i].ad, tamponlar[beklenen[i]].ad, ipler[kimi_bekliyor(i)].ad);
    }
    for (int t = 0; t < tampon_sayisi; t++) {
        char liste[400] = "";
        int adet = 0;
        for (int i = 0; i < ip_sayisi; i++) {
            if (durumlar[i] == KILIT_BEKLIYOR && beklenen[i] == t) {
                strcat(liste, " ");
                strncat(liste, ipler[i].ad, 7);     /* 50 isim diziye sığsın */
                adet++;
            }
        }
        if (adet > 0)
            duyur("    %s kilidini bekleyen %d iş parçacığı:%s", tamponlar[t].ad, adet, liste);
    }
}

/* Kurban olarak en az kurban seçilmiş olan alınır; hep aynı iş parçacığı
 * geri çekilip aç kalmasın (starvation). */
static void kurban_sec(const int dongu[], int n)
{
    int k = dongu[0];
    for (int j = 1; j < n; j++)
        if (kurban_sayisi[dongu[j]] < kurban_sayisi[k])
            k = dongu[j];
    kurban[k] = 1;
    kurban_sayisi[k]++;
    duyur("    Kurban: %s (elindeki kilidi bırakacak)", ipler[k].ad);
}

static void donguleri_ara(void)
{
    int dongu[MAX_IP];
    for (int i = 0; i < ip_sayisi; i++) {
        int n = dongu_bul(i, dongu);
        int cozuluyor = 0;              /* bu döngü için kurban seçilmiş mi */
        for (int k = 0; k < n; k++)
            cozuluyor |= kurban[dongu[k]];
        if (n > 0 && !cozuluyor) {
            toplam_kilitlenme++;
            kilitlenmeyi_yaz(dongu, n);
            kurban_sec(dongu, n);
        }
    }
}

/* Uzun süredir bloke olanları bildirir. Herkes blokeyse sinyal verecek kimse
 * kalmamıştır: kilit döngüsü olmasa bile sistem kilitlenmiştir (örneğin birbirini
 * besleyen iki tampon da dolunca). Bu durum yalnızca bildirilir. */
static void blokeleri_ara(void)
{
    static const char *neden[] = { "", "kilidini", "tamponunda boş yer", "tamponunda veri" };
    static int bildirildi = 0;
    int bloke = 0;

    for (int i = 0; i < ip_sayisi; i++) {
        if (durumlar[i] == CALISIYOR || simdi() - bekleme_basi[i] < UZUN_BEKLEME)
            continue;
        bloke++;
        if (!uyarildi[i]) {
            uyarildi[i] = 1;
            duyur("UYARI: %s uzun süredir bloke, %s %s bekliyor",
                  ipler[i].ad, tamponlar[beklenen[i]].ad, neden[durumlar[i]]);
        }
    }
    if (bloke == ip_sayisi && !bildirildi) {
        bildirildi = 1;
        toplam_kilitlenme++;
        duyur("*** KİLİTLENME %d: bütün iş parçacıkları bloke, sistem ilerleyemiyor ***",
              toplam_kilitlenme);
    }
}

DWORD WINAPI dedektor(LPVOID arg)
{
    (void)arg;
    while (calisiyor) {
        uyu_ms(TARAMA_ARALIGI);
        EnterCriticalSection(&tablo_kilidi);
        donguleri_ara();
        blokeleri_ara();
        LeaveCriticalSection(&tablo_kilidi);
    }
    return 0;
}
