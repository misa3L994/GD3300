// Stub minimo de Arduino para probar GD3300 en la computadora (g++).
// Solo lo que usa la libreria: Stream, Serial, delay(), millis(), F(), HEX.
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <deque>

typedef uint8_t byte;
#define HEX 16
#define F(s) (s)

extern unsigned long fakeMillis;
inline unsigned long millis() { return fakeMillis; }
inline void delay(unsigned long) {}

class Stream {
public:
    virtual int available() = 0;
    virtual int read() = 0;
    virtual size_t write(uint8_t b) = 0;
    virtual ~Stream() {}
};

// Puerto del MP3 simulado: lo que la prueba "recibe" se encola en rx
class FakeSerial : public Stream {
public:
    std::deque<uint8_t> rx;
    int available() override { return (int)rx.size(); }
    int read() override {
        if (rx.empty()) return -1;
        uint8_t b = rx.front(); rx.pop_front(); return b;
    }
    size_t write(uint8_t) override { return 1; }
};

// Serial de debug: imprime a stdout
struct DebugSerial {
    void print(const char *s) { printf("%s", s); }
    void print(char c) { printf("%c", c); }
    void print(int v, int base) { printf(base == HEX ? "%X" : "%d", v); }
    void println() { printf("\n"); }
};
extern DebugSerial Serial;
