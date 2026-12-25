/*
 * consumer.c - Tüketici: tampondan öğe alır ve işler.
 *
 * Bazı tüketiciler aktarıcıdır (B>C3>A): aldığı öğeyi işleyip başka tampona
 * ekler. Aktarım iki farklı şekilde yapılabilir, aşağıya bakınız.
 */
#include "consumer.h"
#include "buffer.h"
#include "common/utils.h"
#include "deadlock.h"

/* Güvenli aktarım: önce al, kilidi bırak, işle, sonra ekle. Aynı anda tek kilit
 * tutulduğu için "tut ve bekle" (hold and wait) koşulu hiç oluşmaz. */
static void aktar_guvenli(IsParcacigi *ip)
{
    int deger;
    if (!veri_al(ip, ip->giris, &deger))
        return;
    uyu_ms(ip->sure_ms);
    veri_koy(ip, ip->cikis, deger + 1);
}

/* Güvensiz aktarım: giriş kilidi elindeyken çıkış kilidini de ister. A>C1>B ve
 * B>C2>A aynı anda çalışırsa kilitleri zıt sırada alırlar ve kilitlenirler:
 *
 *      C1: wait(A.mutex)  ...  wait(B.mutex)
 *      C2: wait(B.mutex)  ...  wait(A.mutex)
 *
 * Deney 3'te kilitlenme oluşturmak için bilerek kullanılır. */
static void aktar_guvensiz(IsParcacigi *ip)
{
    Tampon *giris = &tamponlar[ip->giris];
    Tampon *cikis = &tamponlar[ip->cikis];

    if (!veri_bekle(ip, ip->giris))
        return;
    if (!bos_yer_bekle(ip, ip->cikis)) {
        semafor_artir(giris->full);
        return;
    }

    int tamam = 0;
    if (kilit_al(ip, ip->giris)) {
        uyu_ms(1);      /* ikinci kilitten önce kısa iş: kilitlenmeyi olası kılar */
        if (kilit_al(ip, ip->cikis)) {
            int deger = tampondan_cikar(ip, ip->giris);
            tampona_ekle(ip, ip->cikis, deger + 1);
            kilit_birak(ip, ip->cikis);
            tamam = 1;
        }
        kilit_birak(ip, ip->giris);
    }

    if (tamam) {
        semafor_artir(giris->empty);
        semafor_artir(cikis->full);
    } else {
        /* Vazgeçildi: hiçbir öğe taşınmadı, semaforlar eski haline döner. */
        semafor_artir(giris->full);
        semafor_artir(cikis->empty);
        if (kurban_mi(ip->no)) {
            log_yaz("%s, kurban seçildi ve elindeki kilidi bıraktı", ip->ad);
            kurban_bitti(ip->no);
        }
    }
    uyu_ms(ip->sure_ms);
}

DWORD WINAPI tuketici(LPVOID arg)
{
    IsParcacigi *ip = arg;
    int deger;

    while (calisiyor) {
        if (ip->cikis == YOK) {             /* düz tüketici */
            if (veri_al(ip, ip->giris, &deger))
                uyu_ms(ip->sure_ms);        /* hesaplamayı simüle eder */
        } else if (guvensiz_mod) {
            aktar_guvensiz(ip);
        } else {
            aktar_guvenli(ip);
        }
    }
    return 0;
}
