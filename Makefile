# MinGW ile kullanım (komut istemi veya PowerShell):
#   mingw32-make            programı derler (pc_sim.exe)
#   mingw32-make run        örnek yapılandırmayı çalıştırır
#   mingw32-make deneyler   bütün deneyleri sırayla çalıştırır (yaklaşık 6 dakika)
#   mingw32-make clean      derlenen dosyayı siler

SHELL = cmd.exe
CC = gcc
CFLAGS = -Wall -Wextra -std=gnu11 -Isrc
KAYNAK = $(wildcard src/*.c src/common/*.c)
BASLIK = $(wildcard src/*.h src/common/*.h)

# winmm: timeBeginPeriod işlevi için
pc_sim.exe: $(KAYNAK) $(BASLIK)
	$(CC) $(CFLAGS) -o pc_sim.exe $(KAYNAK) -lwinmm

run: pc_sim.exe
	pc_sim.exe configs/ornek.conf

deneyler: pc_sim.exe
	if not exist cikti mkdir cikti
	pc_sim.exe configs/deney1.conf log.txt > cikti/deney1.txt
	pc_sim.exe configs/deney2.conf log.txt > cikti/deney2.txt
	pc_sim.exe configs/deney3.conf log.txt > cikti/deney3.txt
	pc_sim.exe configs/deney3_guvenli.conf log.txt > cikti/deney3_guvenli.txt
	pc_sim.exe configs/deney4.conf log.txt > cikti/deney4.txt
	pc_sim.exe configs/deney5.conf log.txt > cikti/deney5.txt

clean:
	if exist pc_sim.exe del pc_sim.exe
	if exist log.txt del log.txt

.PHONY: run deneyler clean
