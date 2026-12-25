/*
 * config.h - Yapılandırma dosyası okuyucu.
 */
#ifndef CONFIG_H
#define CONFIG_H

/* Dosyayı okur, tamponlar[] ve ipler[] dizilerini doldurur.
 * Başarılıysa 1, hata varsa mesaj yazıp 0 döndürür. */
int yapilandirma_oku(const char *dosya);

#endif
