/*
 * producer.c - Üretici: belirli aralıklarla tamsayı üretip tampona ekler.
 */
#include "producer.h"
#include "buffer.h"
#include "common/utils.h"

DWORD WINAPI uretici(LPVOID arg)
{
    IsParcacigi *ip = arg;
    /* Hangi öğeyi kimin ürettiği log'da belli olsun: ilk iş parçacığı
     * 1000001, 1000002, ... ikincisi 2000001, 2000002, ... üretir. */
    int deger = (ip->no + 1) * 1000000;

    while (calisiyor) {
        uyu_ms(ip->sure_ms);                /* üretim süresi */
        if (!calisiyor)
            break;
        deger++;
        veri_koy(ip, ip->cikis, deger);     /* tampon doluysa içeride bekler */
    }
    return 0;
}
