/*
 * main.c - Yapılandırmayı okur, iş parçacıklarını başlatır, süre dolunca durdurur.
 *
 * Kullanım: pc_sim yapilandirma.conf [log.txt]
 *   Log dosyası verilmezse bütün olaylar terminale yazılır.
 *   Verilirse olaylar dosyaya, kilitlenmeler ve özet terminale yazılır.
 */
#include "buffer.h"
#include "common/utils.h"
#include "config.h"
#include "consumer.h"
#include "deadlock.h"
#include "metrics.h"
#include "producer.h"
#include "system.h"

#include <stdio.h>
#include <stdlib.h>
#include <windows.h>

/* system.h'de bildirilen genel değişkenler */
Tampon tamponlar[MAX_TAMPON];
int tampon_sayisi = 0;
IsParcacigi ipler[MAX_IP];
int ip_sayisi = 0;
int calisma_suresi = 0;
int guvensiz_mod = 0;
volatile LONG calisiyor = 1;

static HANDLE ip_baslat(LPTHREAD_START_ROUTINE islev, LPVOID arg)
{
    HANDLE h = CreateThread(NULL, 0, islev, arg, 0, NULL);
    if (h == NULL) {
        fprintf(stderr, "İş parçacığı oluşturulamadı\n");
        exit(1);
    }
    return h;
}

int main(int argc, char *argv[])
{
    SetConsoleOutputCP(CP_UTF8);    /* Türkçe karakterler doğru görünsün */
    setvbuf(stdout, NULL, _IOFBF, 4096);    /* satırlar harf harf değil, bütün yazılsın */
    zaman_hazirla();

    if (argc != 2 && argc != 3) {
        fprintf(stderr, "Kullanım: %s yapilandirma.conf [log.txt]\n", argv[0]);
        return 1;
    }
    if (!yapilandirma_oku(argv[1]))
        return 1;
    if (!log_ac(argc == 3 ? argv[2] : NULL)) {
        fprintf(stderr, "Log dosyası açılamadı: %s\n", argv[2]);
        return 1;
    }
    for (int t = 0; t < tampon_sayisi; t++) {
        if (!tampon_olustur(&tamponlar[t])) {
            fprintf(stderr, "Tampon oluşturulamadı: %s\n", tamponlar[t].ad);
            return 1;
        }
    }
    tablo_hazirla();
    printf("%s: %d tampon, %d iş parçacığı, %d sn%s\n", argv[1], tampon_sayisi, ip_sayisi,
           calisma_suresi, guvensiz_mod ? ", güvensiz mod" : "");
    fflush(stdout);

    /* İş parçacıklarını başlat: girişi olmayan üretici, diğerleri tüketicidir */
    double bas = simdi();
    for (int i = 0; i < ip_sayisi; i++)
        ipler[i].tutamac = ip_baslat(ipler[i].giris == YOK ? uretici : tuketici, &ipler[i]);
    HANDLE dedektor_tutamac = ip_baslat(dedektor, NULL);

    Sleep(calisma_suresi * 1000);

    /* Durdur: bekleyenler en geç 20 ms içinde bayrağı görüp çıkar */
    InterlockedExchange(&calisiyor, 0);
    for (int i = 0; i < ip_sayisi; i++) {
        WaitForSingleObject(ipler[i].tutamac, INFINITE);
        CloseHandle(ipler[i].tutamac);
    }
    WaitForSingleObject(dedektor_tutamac, INFINITE);
    CloseHandle(dedektor_tutamac);

    int tutarli = ozet_yaz(simdi() - bas);
    for (int t = 0; t < tampon_sayisi; t++)
        tampon_sil(&tamponlar[t]);
    log_kapat();
    return tutarli ? 0 : 1;
}
