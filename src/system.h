/*
 * system.h - Bütün dosyaların ortak kullandığı yapılar ve genel değişkenler.
 */
#ifndef SYSTEM_H
#define SYSTEM_H

#include <windows.h>

#define MAX_TAMPON 10
#define MAX_IP     50      /* en fazla iş parçacığı sayısı */
#define AD_UZUNLUK 16
#define YOK        (-1)    /* "tampon yok" veya "iş parçacığı yok" anlamında */

/* Sınırlı tampon (bounded buffer): dairesel dizi ve üç semafor.
 * HANDLE, Windows'un semafor ve iş parçacığı gibi nesneler için verdiği tutamaçtır. */
typedef struct {
    char ad[AD_UZUNLUK];
    int boyut;
    int *veri;
    int in;             /* sıradaki öğenin yazılacağı yer */
    int out;            /* sıradaki öğenin okunacağı yer */
    int sayac;          /* tampondaki öğe sayısı */

    HANDLE mutex;       /* karşılıklı dışlama, başlangıç değeri 1 */
    HANDLE empty;       /* boş yer sayısı, başlangıç değeri boyut */
    HANDLE full;        /* dolu yer sayısı, başlangıç değeri 0 */

    long kilit_istek;   /* mutex kaç kez alındı */
    long kilit_dolu;    /* bunların kaçında mutex başkasındaydı (çekişme) */
} Tampon;

/* Üretici veya tüketici iş parçacığı */
typedef struct {
    char ad[AD_UZUNLUK];
    int no;             /* dizideki sırası */
    int giris;          /* okuduğu tampon, üreticide YOK */
    int cikis;          /* yazdığı tampon, düz tüketicide YOK */
    int sure_ms;        /* üretme aralığı veya tüketme süresi */
    HANDLE tutamac;     /* iş parçacığının tutamacı */

    /* Ölçümler: bunları yalnızca iş parçacığının kendisi değiştirir,
     * main ise iş parçacığı bittikten sonra okur. */
    long eklenen;           /* tampona koyduğu öğe sayısı */
    long alinan;            /* tampondan aldığı öğe sayısı */
    long bekleme_sayisi;    /* kaç kez bloke oldu */
    double kilit_bekleme;   /* mutex beklerken geçen süre (sn) */
    double tampon_bekleme;  /* boş yer veya veri beklerken geçen süre (sn) */
} IsParcacigi;

extern Tampon tamponlar[MAX_TAMPON];
extern int tampon_sayisi;
extern IsParcacigi ipler[MAX_IP];
extern int ip_sayisi;
extern int calisma_suresi;      /* yapılandırmadaki t değeri (sn) */
extern int guvensiz_mod;        /* 1 ise aktarıcılar iki kilidi iç içe alır */
extern volatile LONG calisiyor; /* süre dolunca 0 olur, herkes döngüden çıkar */

#endif
