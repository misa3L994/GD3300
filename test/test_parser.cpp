// Pruebas del lector de tramas de GD3300 en la computadora.
// Correr: test/run_host_tests.sh
#include "GD3300.h"
#include <vector>

unsigned long fakeMillis = 0;
DebugSerial Serial;

static int failures = 0;
#define CHECK(cond, msg) do { if (!(cond)) { printf("FALLA: %s (linea %d)\n", msg, __LINE__); failures++; } else { printf("ok: %s\n", msg); } } while (0)

static const uint16_t NONE = 0x0000, COMPLETE = 0x0002, ERROR = 0x0003, ACK = 0x0004;

// Trama de respuesta de 10 bytes con checksum correcto
static std::vector<uint8_t> frame(uint8_t rsp, uint8_t data) {
    std::vector<uint8_t> f = {0x7E, 0xFF, 0x06, rsp, 0x00, 0x00, data};
    uint16_t sum = 0;
    for (int i = 1; i <= 6; i++) sum += f[i];
    uint16_t cs = (uint16_t)(0 - sum);
    f.push_back(cs >> 8); f.push_back(cs & 0xFF); f.push_back(0xEF);
    return f;
}
static void feed(FakeSerial &s, const std::vector<uint8_t> &b) { for (auto x : b) s.rx.push_back(x); }

// Llama a MP3Answer() hasta vaciar el buffer y devuelve los eventos != 0
static std::vector<uint16_t> drain(GD3300 &mp3, FakeSerial &s) {
    std::vector<uint16_t> ev;
    for (int i = 0; i < 50; i++) {
        uint16_t a = mp3.MP3Answer();
        if (a) ev.push_back(a);
        if (s.rx.empty() && a == 0) break;
    }
    return ev;
}

int main() {
    {   // el ACK de la documentacion: 7E FF 06 41 00 00 00 FE BA EF
        FakeSerial s; GD3300 mp3; mp3.begin(s);
        auto f = frame(0x41, 0);
        CHECK(f[7] == 0xFE && f[8] == 0xBA, "checksum igual al ejemplo del manual (FE BA)");
        feed(s, f);
        auto ev = drain(mp3, s);
        CHECK(ev.size() == 1 && ev[0] == ACK, "ACK simple");
    }
    {   // ACK + COMPLETE + ACK en un solo bloque (antes se perdia el COMPLETE)
        FakeSerial s; GD3300 mp3; mp3.begin(s);
        feed(s, frame(0x41, 0)); feed(s, frame(0x3D, 5)); feed(s, frame(0x41, 0));
        auto ev = drain(mp3, s);
        CHECK(ev.size() == 3 && ev[0] == ACK && ev[1] == COMPLETE && ev[2] == ACK,
              "ACK+COMPLETE+ACK juntos: no se pierde el COMPLETE");
    }
    {   // COMPLETE partido entre dos lecturas
        FakeSerial s; GD3300 mp3; mp3.begin(s);
        auto f = frame(0x3D, 7);
        feed(s, std::vector<uint8_t>(f.begin(), f.begin() + 4));
        CHECK(mp3.MP3Answer() == NONE, "trama partida: primera mitad no da evento");
        feed(s, std::vector<uint8_t>(f.begin() + 4, f.end()));
        CHECK(mp3.MP3Answer() == COMPLETE, "trama partida: segunda mitad da COMPLETE");
    }
    {   // ruido sin 0x7E (antes desbordaba ansbuf[15]) y luego una trama valida
        FakeSerial s; GD3300 mp3; mp3.begin(s);
        for (int i = 0; i < 100; i++) s.rx.push_back((uint8_t)(i * 7 + 1) == 0x7E ? 0x00 : (uint8_t)(i * 7 + 1));
        feed(s, frame(0x3D, 1));
        auto ev = drain(mp3, s);
        CHECK(ev.size() == 1 && ev[0] == COMPLETE, "100 bytes de ruido: se ignoran y se lee la trama siguiente");
    }
    {   // checksum malo
        FakeSerial s; GD3300 mp3; mp3.begin(s);
        auto f = frame(0x3D, 3); f[8] ^= 0x01;
        feed(s, f);
        CHECK(drain(mp3, s).empty(), "checksum malo: se descarta");
    }
    {   // 0x3D dentro de otra respuesta (antes era un falso COMPLETE)
        FakeSerial s; GD3300 mp3; mp3.begin(s);
        feed(s, frame(0x4C, 0x3D));  // "playing: 61"
        auto ev = drain(mp3, s);
        CHECK(ev.size() == 1 && ev[0] == 0x3D && mp3.answerData() == 0x3D,
              "byte 0x3D como dato: no es COMPLETE");
    }
    {   // COMPLETE duplicado dentro de la ventana -> un evento; fuera -> dos
        FakeSerial s; GD3300 mp3; mp3.begin(s);
        fakeMillis = 1000;
        feed(s, frame(0x3D, 9)); feed(s, frame(0x3D, 9));
        auto ev = drain(mp3, s);
        CHECK(ev.size() == 1 && ev[0] == COMPLETE, "COMPLETE duplicado inmediato: un solo evento");
        fakeMillis = 5000;
        feed(s, frame(0x3D, 9));
        ev = drain(mp3, s);
        CHECK(ev.size() == 1 && ev[0] == COMPLETE, "mismo COMPLETE 4 s despues: es otro audio");
    }
    {   // trama de 8 bytes sin checksum
        FakeSerial s; GD3300 mp3; mp3.begin(s);
        feed(s, {0x7E, 0xFF, 0x06, 0x3D, 0x00, 0x00, 0x02, 0xEF});
        fakeMillis = 9000;
        auto ev = drain(mp3, s);
        CHECK(ev.size() == 1 && ev[0] == COMPLETE, "trama de 8 bytes sin checksum");
    }
    {   // error con su codigo
        FakeSerial s; GD3300 mp3; mp3.begin(s);
        feed(s, frame(0x40, 0x06));
        auto ev = drain(mp3, s);
        CHECK(ev.size() == 1 && ev[0] == ERROR && mp3.answerData() == 0x06, "error con codigo en answerData()");
    }
    {   // trama truncada seguida de una completa (resincroniza en el 0x7E)
        FakeSerial s; GD3300 mp3; mp3.begin(s);
        auto f = frame(0x41, 0);
        feed(s, std::vector<uint8_t>(f.begin(), f.begin() + 5));
        feed(s, frame(0x3D, 4));
        fakeMillis = 20000;
        auto ev = drain(mp3, s);
        CHECK(ev.size() == 1 && ev[0] == COMPLETE, "trama truncada + trama completa: se recupera");
    }
    {   // debug: imprime tramas enviadas y recibidas
        FakeSerial s; GD3300 mp3; mp3.begin(s); mp3.showDebug(true);
        mp3.playF(2, 3);
        feed(s, frame(0x41, 0));
        CHECK(mp3.MP3Answer() == ACK, "debug activo no altera la lectura");
    }

    printf("\n%s (%d fallas)\n", failures ? "FALLARON PRUEBAS" : "TODAS LAS PRUEBAS PASARON", failures);
    return failures ? 1 : 0;
}
