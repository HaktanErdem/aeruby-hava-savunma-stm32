CC = gcc
CFLAGS = -std=gnu11 -Wall -Wextra -O2 -Istub -I../Core/Inc
SRC = ../Core/Src

all: birim_testleri takip_simulasyonu entegrasyon_testi
	./birim_testleri
	./entegrasyon_testi
	./entegrasyon_testi acilis
	./takip_simulasyonu sabit | tail -1
	./takip_simulasyonu hareketli | tail -1

birim_testleri: birim_testleri.c $(SRC)/komut.c $(SRC)/pid.c $(SRC)/odak.c $(SRC)/step_motor.c $(SRC)/lidar.c
	$(CC) $(CFLAGS) $^ -o $@ -lm

takip_simulasyonu: takip_simulasyonu.c $(SRC)/pid.c $(SRC)/step_motor.c
	$(CC) $(CFLAGS) $^ -o $@ -lm

entegrasyon_testi: entegrasyon_testi.c $(SRC)/main.c ../Core/Inc/main.h mock/stm32f4xx_hal.h $(SRC)/komut.c $(SRC)/pid.c $(SRC)/odak.c $(SRC)/step_motor.c $(SRC)/lidar.c $(SRC)/seri_port.c
	$(CC) -std=gnu11 -Wall -Wextra -O1 -g -fsanitize=address,undefined -Imock -I../Core/Inc $(filter-out $(SRC)/main.c %.h,$^) -o $@ -lm

clean:
	rm -f birim_testleri takip_simulasyonu entegrasyon_testi
