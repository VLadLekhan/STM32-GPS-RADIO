CC = gcc
CFLAGS = -Wall -Wextra -g -O0 -I libs/nmea

test_nmea: tests/test_nmea.c libs/nmea/nmea.c libs/nmea/nmea.h
	$(CC) $(CFLAGS) tests/test_nmea.c libs/nmea/nmea.c -o test_nmea -lm

test: test_nmea
	./test_nmea

debug: test_nmea
	gdb -q ./test_nmea

clean:
	rm -f test_nmea