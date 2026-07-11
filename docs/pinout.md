# TMP89FM42UG Pinout — Samsung Microwave Board Spot Welder Conversion

Complete, hardware-verified pin reference for reusing a Samsung microwave oven
control board (Toshiba TMP89FM42UG MCU, TLCS-870/C1 core) as a spot welder
controller. All assignments below were confirmed by reverse-engineering and
live firmware testing.

> ⚠️ **Safety warning** — this project switches **mains voltage** and drives a
> microwave oven transformer rewound for high-current welding. The
> zero-cross detector connects to mains L through an optocoupler; only the
> isolated low-voltage side is safe to probe. If you replicate this, you are
> responsible for your own safety. Never probe the mains side without proper
> isolation equipment.

## System Overview

| Parameter | Value |
|-----------|-------|
| MCU | Toshiba TMP89FM42UG (TLCS-870/C1, 8-bit) |
| Crystal | 8 MHz |
| CPU clock (CGCR=0x00) | fc/4 = **2 MHz** (500 ns instruction cycle) |
| RAM | 2 KB (0x0040–0x083F) |
| Flash | 32 KB (0x8000–0xFFFF), self-programmable in 4 KB sectors |
| Supply | 5 V from onboard regulator |

## Control & Input Pins

| MCU Pin | Function | Direction | Notes |
|---------|----------|-----------|-------|
| **P03** | PSU mode select | Output | LOW → optocoupler → LNK564P feedback → 12 V mode. HIGH = 6 V standby |
| **P11** | Zero-cross detect | Input | PC817 output; see [Zero-Cross Detection](#zero-cross-detection) |
| **P12** | Relay arm / protection | Output | Charge-pump drive; see [Relay Arming Circuit](#relay-arming-circuit) |
| **P13** | Weld relay (big) | Output | HIGH = coil ON. Only conducts while P12 chain is armed |
| **P25** | Auxiliary relay (small) | Output | HIGH = coil ON. Push-pull (clear P2OUTCR bit 5) |
| **P42** | Trigger button * | Input, pull-up | Active LOW. Firmware uses hold-to-fire |
| **P43** | Rotary encoder S2 * | Input, pull-up | Quadrature; 4 edges per detent |
| **P44** | Rotary encoder S1 * | Input, pull-up | |
| **P45** | Encoder push button * | Input, pull-up | Active LOW; short/long press |
| **P74** | Piezo speaker | Output | Software toggle (~500 Hz) for beeps |
| **P20/P21** | TXD0/RXD0 | Serial | Programming interface (Serial PROM mode) |

\* **Hardware modification** — these pins originally connect to the
microwave's button/membrane panel. For the spot welder, that panel is
removed and replaced with a **rotary encoder with push button** (S1/S2/KEY
on P44/P43/P45) plus a separate trigger button on P42, wired directly to the
button-panel connections. The MCU's internal pull-ups are used, so the
encoder and buttons just switch to GND.

## Zero-Cross Detection

A PC817 optocoupler senses mains L through series resistors. On the isolated
side, the phototransistor output is pulled up to +5 V through 20 kΩ and feeds
P11 through 2 kΩ:

- **Mains away from zero** → LED conducts → transistor on → **P11 LOW**
- **Mains near zero volts** → LED off → **P11 HIGH** (pull-up)

Measured signal geometry at 50 Hz mains:

| Property | Value |
|----------|-------|
| P11 HIGH phase | ~10.7 ms |
| P11 LOW phase | ~9.4 ms |
| Edge position vs. true zero | rising ~0.35 ms early, falling ~0.35 ms late |
| Edge quality | bounces at transitions — firmware applies a 3 ms lockout after each accepted edge |

**Both edges are zero crossings.** The asymmetry comes from the opto LED's
conduction threshold and is small enough to ignore next to relay timing
jitter.

### Zero-cross synchronized relay switching

The weld relay has an operate time of **15 ms** and a release time of **5 ms**
(excluding contact bounce). With zero crossings every 10 ms:

- **Close at a zero**: energize the coil at *ZC edge + 5 ms* → contacts close
  at edge + 20 ms = exactly two half-cycles later, on a zero crossing
- **Open at a zero**: de-energize at *ZC edge + 5 ms* → contacts open at
  edge + 10 ms = the next zero crossing

Both operations start at the same offset, conveniently at the sinus peak.

## Relay Arming Circuit

A safety chain prevents a crashed MCU from holding the weld relay closed.
P13 can only energize the relay while a 1 µF capacitor keeps a KRC246M
Darlington chain saturated — and that capacitor is AC-coupled to P12, so it
only charges on **transitions**, never from a stuck level:

```
P12 → 4.7 nF → KRA226 (PNP) base
               KRA226 emitter   → +5 V
               KRA226 collector → 1 µF → KRC246M → KRC246M → P13 relay path
```

Firmware drive requirements (both verified on hardware):

1. **Arm pulse** before firing: `LOW → 1 ms → HIGH → 1 ms → LOW`
2. **Charge pump** while the relay must hold: toggle P12 every 1 ms
   (~500 Hz). A single charge drains in well under a second and the relay
   drops out.

Disarming = drive P12 HIGH and stop pumping; the capacitor discharges through
47 kΩ (τ ≈ 47 ms).

An additional **physical safety switch sits in the AC load path**, so current
only flows while the operator holds the welding switch closed regardless of
firmware state.

## Display

**Type:** 4-digit 7-segment + colon, common anode, multiplexed
(layout `88:88`).

### Digit select pins (via KRA22x NPN pre-drivers — inverting: MCU LOW = digit ON)

| MCU Pin | Display Pin | Pre-driver | Digit |
|---------|------------|------------|-------|
| P81 | 1 (sel_0) | KRA227 | *Not used* |
| P80 | 2 (sel_1) | KRA226 | Digit 1 (no DP) |
| P91 | 3 (sel_2) | KRA229 | Digit 2 (no DP) |
| P90 | 4 (sel_3) | KRA228 | Digit 3 + upper colon dot on seg_H |
| P77 | 5 (sel_4) | KRA230 | Digit 4 + lower colon dot on seg_H |

### Segment pins (direct drive via resistors — MCU LOW = segment ON)

| MCU Pin | Display Pin | Segment |
|---------|------------|---------|
| PB7 | 13 | A (top) |
| PB6 | 12 | B (upper right) |
| PB5 | 11 | C (lower right) |
| PB4 | 10 | D (bottom) |
| P73 | 9 | E (lower left) |
| P72 | 8 | F (upper left) |
| P71 | 7 | G (middle) |
| P70 | 6 | H (DP / colon dots) |

```
         PB7=seg_A (top)
        ---------
       |         |
PB6=B  |         |  P72=seg_F
       |  P71=   |
        ---seg_G--
       |         |
PB5=C  |         |  P73=seg_E
       |         |
        ---------
         PB4=seg_D

P70=seg_H (DP/colon dots, digits 3+4 only)
```

**Colon control:** upper dot = digit 3 selected + seg_H LOW; lower dot =
digit 4 selected + seg_H LOW.

Refresh: one digit per timer tick at 1953 Hz → ~488 Hz full-frame,
flicker-free.

## Port Configuration Checklist

For any output pin on this MCU:

1. `PxFC` — clear the function bit (force GPIO, not alternate function)
2. `ADCCR1/ADCCR2 = 0` — disable ADC (Port 1 pins share analog inputs)
3. `P2OUTCR` — clear bit for push-pull (Port 2 only; set = open-drain)
4. `PxCRn = 1` — set direction to output
5. `PxDR` bit — set output level

## Programming Interface (Serial PROM mode)

Flashing uses an Arduino UNO as a serial programmer:

| Arduino | TMP89FM42UG | Function |
|---------|-------------|----------|
| D2 | MODE | PROM mode entry (LOW at reset = normal boot) |
| D3 | RESET | Chip reset |
| D8 | TXD0 / P20 | Serial data to MCU |
| D9 | RXD0 / P21 | Serial data from MCU |
| GND | GND | Common ground |
| 5V | VDD | Power (both sides 5 V — no level shifting) |

The boot ROM auto-detects the baud rate from the first sync byte (0x86).
Note: the boot ROM uses timer TCA0 for baud detection and leaves it running —
application firmware must stop TCA0 before reconfiguring it.
