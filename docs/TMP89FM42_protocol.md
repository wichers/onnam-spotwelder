# TMP89FM42 Serial PROM Mode — Protocol Notes

Practical documentation of the Toshiba TMP89FM42 (TLCS-870/C1) serial
bootloader protocol, as used by this project's Arduino-based programmer
(`arduino_programmer/arduino_programmer.ino`) and flash tool
(`flash_firmware.py`).

Register/command details are condensed from chapter 22 of the Toshiba
datasheet (*TMP89FM42 — 8 Bit Microcontroller TLCS-870/C1 Series*, 2009);
the behavioral notes marked **[verified]** come from working with real
hardware.

## Wiring

Any 5 V UART-capable controller works. This project uses an Arduino UNO:

| Arduino | TMP89FM42 | Function |
|---------|-----------|----------|
| D2 | MODE | PROM-mode select |
| D3 | RESET | Chip reset |
| D8 | TXD0 / P20 | Serial data from MCU |
| D9 | RXD0 / P21 | Serial data to MCU |
| GND | GND | Common ground |
| 5V | VDD | Power |

No pull-ups or level shifting needed — direct 1:1 connection.
**[verified]** On the UNO, use AltSoftSerial (Timer1-based); SoftwareSerial
has too much bit jitter and corrupts echoes (e.g. 0x63 arrives as 0xE3).

## Entering Serial PROM Mode

1. Power VDD
2. MODE = LOW, RESET = LOW
3. RXD0/P21 idle HIGH
4. Wait ~100 ms for stabilization
5. MODE = HIGH, RESET = HIGH
6. Wait ~200 ms setup period
7. Send matching data 1: `0x86` (UART) — the boot ROM measures this byte's
   bit timing and locks the baud rate for the whole session

(Sending `0x30` instead selects SIO/clocked mode — not used here.)

**[verified]** Entry occasionally fails on the first attempt (no echo);
simply reset and retry. 9600 baud is reliable.

To boot **normally** afterwards: hold MODE LOW while releasing RESET.

## Protocol Rules

These cost us significant reverse-engineering time — the datasheet implies
them at best:

1. **[verified]** The protocol is **byte-by-byte interactive**. Send one
   byte, wait for the chip's echo/response, send the next. Bursting a whole
   command frame does not work.
2. **[verified]** Every session starts with matching data 1 (`0x86`,
   echoed) followed by matching data 2 (`0x79`, echoed), then the operation
   command byte (echoed on success).
3. **[verified]** Addresses and sizes in command frames are **3 bytes** each
   (24-bit, big-endian), even though this part only has 16-bit addresses.
4. **[verified]** After any error the chip transmits an error code (see
   below) and goes **idle** — it must be reset and re-entered. A password
   failure produces **no error code at all**, just silent idle.
5. The boot ROM uses timer TCA0 for the baud measurement and leaves it
   running — application firmware must stop TCA0 before reconfiguring it.

## Operation Commands

| Command | Operation |
|---------|-----------|
| `0xF0` | Flash erase (chip, or 4 KB sectors) |
| `0x30` | Flash write (Intel HEX records, binary form) |
| `0x40` | Flash read |
| `0x60` | RAM loader (load & run a program in RAM) |
| `0x90` | Flash checksum (SUM) output |
| `0xC0` | Product ID output |
| `0xC3` | Flash status output (incl. security state) |
| `0xFA` | Enable security program |

### Erase (`0xF0`)

The erase-area byte (ERASEC) selects:
- `0x08`–`0x0F` — sector erase, 4 KB each (`0x8000`… through `0xFFFF`)
- `0x20`+ — **chip erase**: erases everything and *disables the security
  program* — the escape hatch for a locked chip

Sector erase is refused when security is enabled or option code EPFC_OP is
not `0xFF`. Password authentication precedes erasing unless the chip is
blank or EPFC_OP is `0xFF`.

### Write (`0x30`)

Data is transmitted as Intel HEX records in binary form: each record byte
sent as-is, starting with the `0x3A` (`:`) start mark. Addresses are the
normal MCU-mode flash addresses (`0x8000`–`0xFFFF`); the boot ROM converts
internally. After the EOF record, the chip returns `0x55` (ok) / `0xAA`
(overwrite warning) and a checksum of the full flash area. Refused while
security is enabled (chip erase first).

### Read (`0x40`)

Full frame, in order — every field is mandatory:

```
0x86  →  echo 0x86        matching data 1 (session start)
0x79  →  echo 0x79        matching data 2
0x40  →  echo 0x40        command (or error code ×3)
PNSA[23:16][15:8][7:0]    password count storage address
PCSA[23:16][15:8][7:0]    password comparison start address
[password string]         skipped if 0xFFE0-0xFFFF is all 0xFF (blank part)
ADDR[23:16][15:8][7:0]    start address
SIZE[23:16][15:8][7:0]    byte count — chip then streams the data
[data bytes…]
[SUM high][SUM low]
```

**[verified]** PNSA/PCSA are mandatory *even when no password is set*, and
wrong values cause a **silent** idle (no error code). On a chip with
security/password configured and unknown PNSA/PCSA, flash cannot be read —
chip erase is the only way back in.

### RAM loader (`0x60`)

Loads Intel HEX into RAM (`0x0060`–`0x083F`) and jumps to the address of the
first record — the mechanism for running custom flash tooling on-chip.
Refused while security is enabled.

## Error Codes

| Code (sent ×3) | Meaning |
|----------------|---------|
| `0x63` | Operation command error |
| `0xA1` | Framing error |
| `0xA3` | Overrun error |
| *(nothing)* | Password mismatch — silent idle |

## Checksum

Plain byte sum over the output data, returned high byte first:
`0xA1+0xB2+0xC3+0xD4 = 0x02EA` → `0x02`, `0xEA`.

## Security Model (summary)

- **Password**: PNSA (address holding the password length N ≥ 8), PCSA
  (address where the N-byte password string starts) — both inside the
  application's own flash image. Read/erase commands authenticate against
  it.
- **Security program** (`0xFA`): blocks parallel-mode access and the serial
  write/RAM-loader commands. Cleared only by chip erase.
- **Option codes**: `EPFC_OP` (0xFFFA) = `0xFF` waives erase authentication;
  `DAFC_OP` (0xFFFB) relates to OCD debugging.

## Project Tools

| Tool | Purpose |
|------|---------|
| `arduino_programmer/arduino_programmer.ino` | Interactive PROM-mode bridge (commands: `!ENTER`, `!ERASE`, `!WRITE`/`!HEXDATA`/`!HEXEND`, `!CHECKSUM`, `!BOOT`, `!PING`) |
| `flash_firmware.py` | Full flash cycle: enter PROM mode → chip erase → write `.h16` → verify checksum → boot |
