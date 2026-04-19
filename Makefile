
CFLAGS+=$(shell sdl2-config --cflags) -lm -O3 -march=native
LDFLAGS+=$(shell sdl2-config --libs) -lm

all: main

clean:
	rm *.o 2>/dev/null || true
	rm main 2>/dev/null || true

main: main.o
	$(CC) $(CFLAGS) -o $@ $(LDFLAGS) $^
