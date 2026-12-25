/*
 * main.c - Yapılandırmayı okur, iş parçacıklarını başlatır, süre dolunca durdurur.
 *
 * Kullanım: ./pc_sim yapilandirma.conf [log.txt]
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
#include <unistd.h>

/* system.h'de bildirilen genel değişkenler */
Tampon tamponlar[MAX_TAMPON];
int tampon_sayisi = 0;
IsParcacigi ipler[MAX_IP];
int ip_sayisi = 0;
int calisma_suresi = 0;
int guvensiz_mod = 0;
atomic_int calisiyor = 1;

static void ip_baslat(pthread_t *tid, void *(*islev)(void *), void *arg)
{
    if (pthread_create(tid, NULL, islev, arg) != 0) {
        fprintf(stderr, "İş parçacığı oluşturulamadı\n");
        exit(1);
    }
}

int main(int argc, char *argv[])
{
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

    /* İş parçacıklarını başlat: girişi olmayan üretici, diğerleri tüketicidir */
    pthread_t dedektor_tid;
    double bas = simdi();
    for (int i = 0; i < ip_sayisi; i++)
        ip_baslat(&ipler[i].tid, ipler[i].giris == YOK ? uretici : tuketici, &ipler[i]);
    ip_baslat(&dedektor_tid, dedektor, NULL);

    sleep(calisma_suresi);

    /* Durdur: bekleyenler en geç 20 ms içinde bayrağı görüp çıkar */
    calisiyor = 0;
    for (int i = 0; i < ip_sayisi; i++)
        pthread_join(ipler[i].tid, NULL);
    pthread_join(dedektor_tid, NULL);

    int tutarli = ozet_yaz(simdi() - bas);
    for (int t = 0; t < tampon_sayisi; t++)
        tampon_sil(&tamponlar[t]);
    log_kapat();
    return tutarli ? 0 : 1;
}
