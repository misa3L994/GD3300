/*
 * SerialMP3Player.h - Library for Serial MP3 Player board from Catalex (GD3300 chip)
 * Created by Salvador Rueda Pau, July 23, 2016.
 * License as GPL v3 (http://www.gnu.org/licenses/gpl.html)
 *
 */

#include "Arduino.h"
#include "GD3300.h"


void GD3300::showDebug(bool op){
  // showDebug (op) 0:OFF 1:ON
    _showDebugMessages = op;
}


void GD3300::begin(Stream &s){
  serial = &s;
}


void GD3300::playNext(){
  sendCommand(CMD_NEXT);
}

void GD3300::playPrevious(){
  sendCommand(CMD_PREV);
}

void GD3300::volUp(){
   sendCommand(CMD_VOL_UP);
}

void GD3300::volDown(){
   sendCommand(CMD_VOL_DOWN);
}

void GD3300::setVol(byte v){
   // Set volumen (0-30)
   sendCommand(CMD_SET_VOL, v);
}

void GD3300::playSL(byte n){
   // Play single loop n file
   sendCommand(CMD_PLAY_SLOOP, n);
}

void GD3300::playSL(byte f, byte n){
   // Single loop play n file from f folder
   sendCommand(CMD_PLAY_SLOOP, f, n);
}
void GD3300::playL(bool on){
   // Single loop play n file from f folder
   if(on)sendCommand(CMD_SET_SPLAY, 0, 0);
   else sendCommand(CMD_SET_SPLAY, 0, 1);
}

void GD3300::play(){
   sendCommand(CMD_PLAY);
}

void GD3300::pause(){
   sendCommand(CMD_PAUSE);
}

void GD3300::play(byte n){
   // n number of the file that must be played.
   // n possible values (1-255)
   sendCommand(CMD_PLAYN, n);
}

void GD3300::play(byte n, byte vol){
   // n number of the file that must be played

   sendCommand(CMD_PLAY_W_VOL, vol, n);
}

void GD3300::playF(byte f){
   // Play all files in the f folder

   sendCommand(CMD_FOLDER_CYCLE, f, 0);
}
void GD3300::playF(byte f,byte n){
   // Play all files in the f folder

   sendCommand(CMD_PLAY_F_FILE, f, n);
}

void GD3300::stop(){
   sendCommand(CMD_STOP_PLAY);
}

void GD3300::qPlaying(){
  // Ask for the file is playing
   sendCommand(CMD_PLAYING_N);
}

void GD3300::qStatus(){
   // Ask for the status.
   sendCommand(CMD_QUERY_STATUS);
}

void GD3300::qVol(){
  // Ask for the volumen
   sendCommand(CMD_QUERY_VOLUME);
}

void GD3300::qFTracks(){    // !!! Nonsense answer
  // Ask for the number of tracks folders
   sendCommand(CMD_QUERY_FLDR_TRACKS);
}

void GD3300::qTTracks(){
  // Ask for the total of tracks
   sendCommand(CMD_QUERY_TOT_TRACKS);
}

void GD3300::qTFolders(){
  // Ask for the number of folders
   sendCommand(CMD_QUERY_FLDR_COUNT);
}

void GD3300::sleep(){
  // Send sleep command
  sendCommand(CMD_SLEEP_MODE);
}

void GD3300::wakeup(){
  // Send wake up command
  sendCommand(CMD_WAKE_UP);
}

void GD3300::reset(){
  // Send reset command
  sendCommand(CMD_RESET);
}



void GD3300::sendCommand(byte command){
  sendCommand(command, 0, 0);
}

void GD3300::sendCommand(byte command, byte dat2){
  sendCommand(command, 0, dat2);
}


void GD3300::sendCommand(byte command, byte dat1, byte dat2){
  byte Send_buf[8] = {0}; // Buffer for Send commands.

  // Command Structure 0x7E 0xFF 0x06 CMD FBACK DAT1 DAT2 0xEF

  delay(20);

  Send_buf[0] = 0x7E;    // Start byte
  Send_buf[1] = 0xFF;    // Version
  Send_buf[2] = 0x06;    // Command length not including Start and End byte.
  Send_buf[3] = command; // Command
  Send_buf[4] = 0x01;    // Feedback 0x00 NO, 0x01 YES
  Send_buf[5] = dat1;    // DATA1 datah
  Send_buf[6] = dat2;    // DATA2 datal
  Send_buf[7] = 0xEF;    // End byte

  for(int i=0; i<8; i++)
  {
    serial->write(Send_buf[i]) ;
  }
  if (_showDebugMessages){
     Serial.print(F("Sending: "));
     printFrame(Send_buf, 8);
  }

  // Wait between sending commands (ver GD3300_CMD_DELAY_MS en GD3300.h).
  delay(GD3300_CMD_DELAY_MS);
}

/******************************************************************************/
/* Valores que devuelve MP3Answer() (0 si no hay respuesta completa):
  * 0x0001 -> memory card inserted
  * 0x0011 -> memory card removed
  * 0x0002 -> complete play
  * 0x0003 -> error (codigo en answerData())
  * 0x0004 -> data received correctly (ACK)
  *  -> status
  *  - 0x000A-> stopped
  *  - 0x000B-> playing
  *  - 0x000C-> pause
  * Volumen, conteo de archivos, archivo en reproduccion, archivos por carpeta
  * y numero de carpetas devuelven el dato directo (tambien en answerData()).
  *
  * Devuelve como maximo una respuesta por llamada: si hay varias en el buffer
  * del puerto serie, las siguientes se leen en las siguientes llamadas, asi
  * que ninguna se pierde (antes cada trama sobrescribia a la anterior).
  */
/* Misael Reyes */
uint16_t GD3300::MP3Answer(){
  // Response Structure  0x7E 0xFF 0x06 RSP 0x00 0x00 DAT 0xFE 0xBA 0xEF

  if (!readFrame()) return 0x0000;

  uint16_t decodedMP3Answer = 0x0000;
  byte data = ansbuf[6];
  _lastData = data;

  switch (ansbuf[3])
  {
    case 0x3A:
      decodedMP3Answer = 0x0001; // Memory card inserted.
      break;
    case 0x3B:
      decodedMP3Answer = 0x0011; // Memory card removed.
      break;

    case 0x3D: // Completed play num <data>
      // Algunos modulos mandan el aviso de fin dos veces seguidas: el
      // segundo identico dentro de GD3300_DUP_COMPLETE_MS se ignora.
      if (_haveLastComplete && data == _lastCompleteData &&
          millis() - _lastCompleteMs < GD3300_DUP_COMPLETE_MS) {
        _haveLastComplete = false;
        return 0x0000;
      }
      _haveLastComplete = true;
      _lastCompleteData = data;
      _lastCompleteMs = millis();
      decodedMP3Answer = 0x0002;
      break;

    case 0x40:
      decodedMP3Answer = 0x0003; // Error
      break;

    case 0x41:
      decodedMP3Answer = 0x0004; // Data received correctly.
      break;

    case 0x42:
      switch(data){
        case 0: decodedMP3Answer = 0x0A; break; // Status: stopped
        case 1: decodedMP3Answer = 0x0B; break; // Status: playing
        case 2: decodedMP3Answer = 0x0C; break; // Status: paused
      }
      break;

    case 0x43: // Vol playing
    case 0x48: // File count
    case 0x4C: // Playing
    case 0x4E: // Folder file count
    case 0x4F: // Folder count
      decodedMP3Answer = data;
      break;
  }

  return decodedMP3Answer;
}

byte GD3300::answerData() const {
  return _lastData;
}

/******************************************************************************/
/* readFrame(): lee del puerto serie hasta completar UNA trama valida en
 * ansbuf y devuelve true; si no alcanza, devuelve false y conserva lo leido
 * para la siguiente llamada (una trama puede llegar partida).
 *
 * Trama valida:
 *   10 bytes: 7E FF 06 RSP FB DH DL CH CL EF  (CH CL = 0 - suma de FF..DL)
 *    8 bytes: 7E FF 06 RSP FB DH DL EF        (sin checksum)
 * El checksum siempre empieza en 0xFA-0xFE, asi que un 0xEF en la posicion 7
 * solo puede ser el fin de una trama de 8 bytes.
 * Si los bytes no forman una trama valida se descartan hasta el siguiente
 * 0x7E: el indice nunca pasa del tamano del buffer.
 */
bool GD3300::readFrame(){
  while (serial->available()) {
    byte b = serial->read();

    if (_ansIdx == 0 && b != 0x7E) continue;  // fuera de trama: ruido
    ansbuf[_ansIdx++] = b;

    // Descarta prefijos invalidos y vuelve a sincronizar en el siguiente 0x7E
    while (_ansIdx > 0 && !framePrefixValid()) {
      uint8_t next = 1;
      while (next < _ansIdx && ansbuf[next] != 0x7E) next++;
      for (uint8_t i = next; i < _ansIdx; i++) ansbuf[i - next] = ansbuf[i];
      _ansIdx -= next;
    }

    if (frameComplete()) {
      if (_showDebugMessages) {
        Serial.print(F("Received: "));
        printFrame(ansbuf, _ansIdx);
      }
      _ansIdx = 0;
      return true;
    }
  }
  return false;
}

// Los primeros _ansIdx bytes pueden ser el inicio (o el total) de una trama
bool GD3300::framePrefixValid() const {
  if (_ansIdx >= 1 && ansbuf[0] != 0x7E) return false;
  if (_ansIdx >= 2 && ansbuf[1] != 0xFF) return false;
  if (_ansIdx >= 3 && ansbuf[2] != 0x06) return false;
  if (_ansIdx == 8 && ansbuf[7] == 0xEF) return true;   // trama de 8 bytes
  if (_ansIdx == 10) {
    if (ansbuf[9] != 0xEF) return false;
    uint16_t sum = 0;
    for (uint8_t i = 1; i <= 6; i++) sum += ansbuf[i];
    uint16_t checksum = ((uint16_t)ansbuf[7] << 8) | ansbuf[8];
    return (uint16_t)(sum + checksum) == 0;
  }
  return _ansIdx <= 10;
}

bool GD3300::frameComplete() const {
  return (_ansIdx == 8 && ansbuf[7] == 0xEF) || _ansIdx == 10;
}

void GD3300::printFrame(const byte *buf, uint8_t len) const {
  for (uint8_t i = 0; i < len; i++) {
    if (buf[i] < 16) Serial.print('0');
    Serial.print(buf[i], HEX);
    Serial.print(' ');
  }
  Serial.println();
}
