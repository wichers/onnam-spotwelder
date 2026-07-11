/*
 * TMP89FM42 Serial PROM Programmer v13 — RESTORED working approach
 *
 * enter() sends 0x86 + waits for echo → chip in PROM mode.
 * Each subsequent command starts from matching data 2 (0x79).
 * After any error, chip goes idle → must call !ENTER again.
 *
 * Working commands (from tested v10):
 *   !ENTER    — Hardware + 0x86 → echo 86 → READY
 *   !STATUS   — 79 C3 → echo 79 C3 → Intel HEX status data
 *   !PRODID   — 79 C0 → echo 79 C0 → Intel HEX product data
 *   !CHECKSUM — 79 90 → echo 79 90 → 55/AA + checksum
 *   !ERASE:T  — 79 F0 + password + type → checksum
 *   !READ:A,S — 79 40 + password + addr + size → data + checksum
 *   !WRITE:A,S— 79 30 + password → wait for Intel HEX
 *   !HEXDATA  — Send Intel HEX data record
 *   !HEXEND   — Send end record + read response
 */

#include <AltSoftSerial.h>

#define PIN_MODE     2
#define PIN_RESET    3
#define PIN_LED      13
#define PIN_CHIPTX   9

AltSoftSerial chipSerial;
bool promMode = false;
uint32_t g_pnsa = 0x008000, g_pcsa = 0x008008;  // Works for blank chips (N=0xFF, PCSA+N=0x8107)
int  g_state = 0;
byte g_buf[400];
int  g_len  = 0;

void setup() {
  pinMode(PIN_MODE, OUTPUT); pinMode(PIN_RESET, OUTPUT);
  pinMode(PIN_LED, OUTPUT);  pinMode(PIN_CHIPTX, OUTPUT);
  digitalWrite(PIN_CHIPTX, HIGH);
  digitalWrite(PIN_MODE, LOW); digitalWrite(PIN_RESET, LOW);
  digitalWrite(PIN_LED, LOW);
  Serial.begin(115200); while (!Serial);
  chipSerial.begin(9600);
  Serial.println(F("ARDREADY"));
}

void loop() {
  if (promMode) {
    while (chipSerial.available()) {
      digitalWrite(PIN_LED, HIGH);
      Serial.write(chipSerial.read());
      digitalWrite(PIN_LED, LOW);
    }
  }
  if (!Serial.available()) return;
  String ln = Serial.readStringUntil('\n'); ln.trim();
  if (ln.length() == 0) return;

  if      (ln == "!ENTER")           { enter(); }
  else if (ln == "!EXIT")            { exitP(); }
  else if (ln == "!BOOT")            { boot(); }
  else if (ln == "!PING")            { Serial.println(F("PONG")); }
  else if (!promMode)                { return; }
  // Simple (no password)
  else if (ln == "!STATUS")          { g_len=0; send79(); sw(0xC3,0xC3,true); recv(32,3000); flush(); }
  else if (ln == "!PRODID")          { g_len=0; send79(); sw(0xC0,0xC0,true); recv(32,3000); flush(); }
  else if (ln == "!CHECKSUM")        { g_len=0; send79(); sw(0x90,0x90,true); recv(10,5000); flush(); }
  // Password commands
  else if (ln.startsWith("!READ:"))  { g_len=0; readCmd(ln); }
  else if (ln.startsWith("!WRITE:")) { g_len=0; writeCmd(ln); }
  else if (ln.startsWith("!ERASE:")) { g_len=0; eraseCmd(ln); }
  else if (ln == "!SECURITY")        { g_len=0; passwd(0xFA); recv(10,3000); flush(); }
  // Intel HEX
  else if (ln.startsWith("!HEXDATA:")) { hexData(ln.substring(9)); }
  else if (ln == "!HEXEND")            { hexEnd(); }
  // Config
  else if (ln.startsWith("!PNSA:"))  { pnsaCmd(ln); }
  // Low-level
  else if (ln.startsWith("!RAW:"))   { g_len=0; raw(ln.substring(5)); delay(50); recv(256,1000); flush(); }
}

// ── Session ───────────────────────────────────────────────────

void enter() {
  digitalWrite(PIN_CHIPTX, HIGH);
  digitalWrite(PIN_MODE, LOW); digitalWrite(PIN_RESET, LOW);
  digitalWrite(PIN_LED, HIGH);
  delay(100);
  digitalWrite(PIN_MODE, HIGH); digitalWrite(PIN_RESET, HIGH);
  delay(200);
  while (chipSerial.available()) chipSerial.read();
  // Send matching data 1 — chip auto-detects baud and enters PROM mode
  chipSerial.write((uint8_t)0x86); chipSerial.flush();
  byte e = waitEcho(800);
  digitalWrite(PIN_LED, LOW);
  g_state = 0; g_len = 0;
  promMode = (e == 0x86);
  Serial.print(F("<")); if (e<0x10) Serial.print(F("0"));
  Serial.print(e,HEX);
  Serial.println(promMode ? F(":READY") : F(":FAIL"));
}

void exitP() {
  promMode = false; g_state = 0;
  digitalWrite(PIN_RESET, LOW); digitalWrite(PIN_MODE, LOW);
  delay(10);
  while (chipSerial.available()) chipSerial.read();
  while (Serial.available()) Serial.read();
  Serial.println(F("EXITED"));
}

void boot() {
  promMode = false; g_state = 0;
  // Flush any pending serial
  while (chipSerial.available()) chipSerial.read();
  while (Serial.available()) Serial.read();
  // Hold MODE LOW, RESET LOW for 200ms
  digitalWrite(PIN_MODE, LOW); digitalWrite(PIN_RESET, LOW);
  delay(200);
  // Release RESET with MODE LOW → normal boot
  digitalWrite(PIN_RESET, HIGH);
  delay(100);
  Serial.println(F("BOOTED"));
}

// ── Protocol helpers ──────────────────────────────────────────

void send79() {
  // After 0x86 (sent by enter()), send matching data 2
  sw(0x79, 0x79, true);
}

void passwd(uint8_t op) {
  send79();
  if (!sw(op, op, true)) return;
  send24(g_pnsa);
  send24(g_pcsa);
}

void readCmd(String ln) {
  int c = ln.indexOf(','); if (c<0) return;
  uint32_t a = strtoul(ln.substring(6,c).c_str(),NULL,16);
  uint32_t s = strtoul(ln.substring(c+1).c_str(),NULL,16);
  if (s==0||s>256) return;
  passwd(0x40);
  send24(a);
  chipSerial.write((s>>16)&0xFF); chipSerial.flush(); delay(3);
  chipSerial.write((s>>8)&0xFF);  chipSerial.flush(); delay(3);
  chipSerial.write(s&0xFF);       chipSerial.flush(); delay(5);
  // g_buf already has 2 echo bytes (79,40). Need s data + 2 checksum more.
  // max = current_len + s + 2
  int need = g_len + (int)s + 2;
  recv(need, 5000);
  flush();
}

void writeCmd(String ln) {
  passwd(0x30);
  g_state = 1;
  flush();
}

void eraseCmd(String ln) {
  uint32_t t = strtoul(ln.substring(7).c_str(),NULL,16);
  passwd(0xF0);
  sw((byte)t, 0, false);
  recv(10, 5000);
  flush();
}

void hexData(String hx) {
  if (g_state == 0) { Serial.println(F("<ERR:NOCMD>")); return; }
  while (chipSerial.available()) chipSerial.read();
  raw(hx);
  Serial.println(F("<HEX:OK>"));
}

void hexEnd() {
  if (g_state == 0) { Serial.println(F("<ERR:NOCMD>")); return; }
  // Intel HEX end record (BINARY): :00000001FF → 3A 00 00 00 01 FF
  byte er[] = {0x3A, 0x00, 0x00, 0x00, 0x01, 0xFF};
  for (byte b : er) { chipSerial.write(b); chipSerial.flush(); delay(3); }
  delay(50);
  g_state = 0;
  g_len = 0;
  recv(10, 5000);
  flush();
}

void pnsaCmd(String ln) {
  int c = ln.indexOf(','); if (c<0) return;
  g_pnsa = strtoul(ln.substring(6,c).c_str(),NULL,16);
  g_pcsa = strtoul(ln.substring(c+1).c_str(),NULL,16);
  Serial.print(F("<OK:")); Serial.print(g_pnsa,HEX);
  Serial.print(F(",")); Serial.print(g_pcsa,HEX); Serial.println(F(">"));
}

// ── Byte-level ────────────────────────────────────────────────

byte waitEcho(unsigned long ms) {
  unsigned long s = millis();
  while (millis()-s < ms) {
    if (chipSerial.available()) return chipSerial.read();
  }
  return 0;
}

bool sw(byte tx, byte exp, bool chk) {
  chipSerial.write(tx); chipSerial.flush();
  if (!chk) { delay(3); return true; }
  unsigned long s = millis();
  while (millis()-s < 500) {
    if (chipSerial.available()) {
      byte e = chipSerial.read();
      if (g_len < 390) g_buf[g_len++] = e;
      return (e == exp);
    }
  }
  return false;
}

void send24(uint32_t v) {
  for (int i=2; i>=0; i--) {
    chipSerial.write((v>>(i*8))&0xFF); chipSerial.flush(); delay(3);
  }
}

void recv(int max, unsigned long ms) {
  unsigned long s = millis();
  while (g_len < 390 && (millis()-s) < ms) {
    if (chipSerial.available()) {
      g_buf[g_len++] = chipSerial.read(); s = millis();
      if (max > 0 && g_len >= max) break;
    }
  }
}

void flush() {
  Serial.print(F("<"));
  for (int i=0; i<g_len; i++) {
    if (g_buf[i] < 0x10) Serial.print(F("0"));
    Serial.print(g_buf[i], HEX);
  }
  Serial.println();
}

void raw(String hx) {
  hx.trim();
  for (size_t i=0; i+1 < hx.length(); i+=2)
    chipSerial.write((nib(hx[i])<<4) | nib(hx[i+1]));
  chipSerial.flush();
}

uint8_t nib(char c) {
  if (c>='0'&&c<='9') return c-'0';
  if (c>='A'&&c<='F') return c-'A'+10;
  if (c>='a'&&c<='f') return c-'a'+10;
  return 0;
}
