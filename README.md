# GD3300
 Biblioteca para mp3 Serial / audio_trigger board (GD3300)

## Respuestas del módulo

`MP3Answer()` se llama en cada `loop()` y devuelve **una** respuesta decodificada por llamada (`0x0000` si no hay ninguna completa). Si llegan varias juntas, las siguientes se devuelven en las siguientes llamadas.

| Valor | Respuesta |
|---|---|
| `0x0001` / `0x0011` | Tarjeta SD insertada / retirada |
| `0x0002` | Terminó la reproducción |
| `0x0003` | Error (código en `answerData()`) |
| `0x0004` | Comando recibido (ACK) |
| `0x000A` / `0x000B` / `0x000C` | Estado: detenido / reproduciendo / en pausa |

Solo se aceptan tramas válidas (`7E FF 06 … EF`, de 10 bytes con checksum o de 8 sin él); el ruido y las tramas incompletas se descartan. Un aviso de fin idéntico dentro de `GD3300_DUP_COMPLETE_MS` (200 ms) se toma como duplicado.

## Opciones de compilación

| Macro | Default | Uso |
|---|---|---|
| `GD3300_CMD_DELAY_MS` | `1000` | Espera (bloqueante) después de cada comando |
| `GD3300_DUP_COMPLETE_MS` | `200` | Ventana para ignorar el aviso de fin duplicado |

## Pruebas

El lector de tramas se prueba en la computadora, sin placa:

```bash
test/run_host_tests.sh
```
