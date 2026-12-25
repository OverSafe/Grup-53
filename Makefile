# make           : programı derler
# make run       : örnek yapılandırmayı çalıştırır
# make deneyler  : bütün deneyleri sırayla çalıştırır (yaklaşık 6 dakika)
# make clean     : derlenen dosyayı siler

CC = gcc
CFLAGS = -Wall -Wextra -std=gnu11 -pthread -Isrc
KAYNAK = $(wildcard src/*.c src/common/*.c)
BASLIK = $(wildcard src/*.h src/common/*.h)
DENEYLER = deney1 deney2 deney3 deney3_guvenli deney4 deney5

pc_sim: $(KAYNAK) $(BASLIK)
	$(CC) $(CFLAGS) -o pc_sim $(KAYNAK)

run: pc_sim
	./pc_sim configs/ornek.conf

deneyler: pc_sim
	mkdir -p cikti
	for d in $(DENEYLER); do ./pc_sim configs/$$d.conf log.txt | tee cikti/$$d.txt; done

clean:
	rm -f pc_sim log.txt

.PHONY: run deneyler clean
