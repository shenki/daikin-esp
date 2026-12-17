# P1/P2 packets on a ducted system

What the Daikin P1/P2 bus carries on one ducted system, byte by byte, as
seen by this board. It is a record of observations, not a specification:
other units and wall controllers will differ.

- Outdoor unit: `RZQ100LV1` (from packets 0x35 and 0xA1).
- Indoor unit name as sent in 0x36: `5U7/112`.
- The wall controller is the bus main controller; this board is the
  auxiliary controller at address `F0`.

## Where this comes from

The component logs every packet it receives at `VERY_VERBOSE`. About
25,000 packets were logged over two days in December 2026 while the system
was put through these states:

- off, for five minutes
- cool, with the compressor running and with it stopped
- fan only, dry, and the wall controller's "auto"
- fan speed, setpoint, mode and power changed at the wall controller
- the same changes made from Home Assistant
- the board rebooting while the unit ran

Heat was not run. None of those packets had a CRC error. About forty more
hours were logged with only changed packets recorded.

Each row in the tables says where its meaning comes from:

- **seen**: observed in those logs, with the value changing as described.
- **P1P2MQTT**: from Arnold-n/P1P2MQTT,
  `doc/LogicalFormat/Daikin-protocol-FDY125LV1.md`. That is a different
  model (FDY125LV1), reverse engineered, close but not identical to this
  one.
- **guess**: inferred, not confirmed.

## Framing

```
direction  address  type  payload (0 to 20 bytes)  crc
```

- direction: `00` request from the main controller, `40` response, `80` on
  three packets that get no response (0x10, 0x18 and `80 80 00`).
- address: `00` the indoor unit, `F0` the auxiliary controller, `01` to
  `10` in the 0x20 scan.
- crc: one byte over everything before it, reflected polynomial 0xD9,
  initial value 0.

Byte numbers in the tables count from the first payload byte, the byte after
the type. Packets are shown without the CRC.

Temperatures marked f8.8 are a whole-degree byte followed by a 1/256 byte.

## Cycle

From the log timestamps (taken when each line was logged, so good to
perhaps 20 ms), the main controller repeats roughly this every 3.5 s:

```
00 NN 20   scan, NN steps 00..10, one address per slot
00 f0 38   control            -> auxiliary's response
00 00 10   status             -> 40 00 10
00 f0 38   control            -> auxiliary's response
one of:    1f + 15,  12,  f0 3a
00 00 10 / 00 f0 38 again
80 00 18   no response
one of:    f0 39,  00 00 11
```

So 0x38 comes about twice a second, 0x10 about once, 0x12, 0x15, 0x18, 0x1F
and 0x3A every 3.5 s, 0x11 and 0x39 every 7 s, and each scan address every
21 s. The auxiliary's responses appear about 50 ms after the request in the
log. P1P2MQTT gives 20 to 50 ms for a response and a 120 to 140 ms timeout.
Real timing needs a scope or a logic analyser; the log cannot show it.

## Packets between the main controller and the indoor unit

The auxiliary controller only listens to these.

### 0x10 operating status

Request `00 00 10`, 20 bytes, here with the unit off:

```
00 62 02 19 00 31 00 02 00 00 00 00 00 80 40 00 00 00 00 00
```

| Byte | Values | Meaning | Source |
|---|---|---|---|
| 0 | 00, 01 | Power: 00 off, 01 on | seen |
| 1 | 60, 62, 67 | Target mode: 60 fan, 62 cool, 67 dry; 61 heat and 63 auto from P1P2MQTT | seen |
| 2 | 00, 02 | Active side: 00 in fan only, 02 in cool and dry, 01 heat. It reads 02 with the unit off, so it is not the compressor | seen |
| 3 | 14..1a | Target temperature | seen |
| 5 | 11, 31, 51 | Fan speed: low, medium, high | seen |
| 7 | 02 | Unknown | |
| 13 | see below | Running state bits | seen |
| 14 | 40 | Unknown | |

Response `40 00 10`, 20 bytes:

```
00 00 62 02 19 00 31 00 3a 00 00 00 00 00 80 00 00 00 00 80
```

Power is byte 0 here too. The other fields are one byte later than in the
request: mode at 2, active side at 3, target at 4, fan at 6, running state
at 14. Byte 8 is 3A as in P1P2MQTT. Byte 19 is 80 here, 07 in P1P2MQTT.

#### Running state

Byte 13 of the request and 14 of the response. The response changes first,
by up to a second.

| Bit | Meaning |
|---|---|
| 01 | Unit on |
| 02 | Unknown. Often set for a second or two before the compressor starts and cleared before it stops, but the compressor also starts without it, and it comes on for about 30 s with the unit off |
| 04 | Indoor fan commanded on |
| 20 | Compressor running |
| 80 | Indoor fan stopped |

| Value | Seen when |
|---|---|
| 80 | Off |
| 82 | Off, for about 30 s at a time |
| 05 | On, fan running, compressor stopped (cool at rest, or fan only) |
| 07 | About to start the compressor; also for 30 s in fan only |
| 27 | Cooling or drying, compressor running |
| 25 | For 1 to 2 s as the compressor stops, or as it starts |
| a2 | For 5 s after switching off with the compressor running, then 82, then 80 |
| 81, 83, a3 | Dry starting: fan stopped for 66 s, then bit 02, then the compressor, then 27 |

The compressor bit agrees with the coolant temperature in 0x11 and with the
speed bytes in 0x1F every time. In one cooling run at a 25 degree setpoint
the state went 27, 25, 05, stayed at 05 for four minutes, then 07 and 27;
the coolant temperature read 8 degrees before, 22 at the end of the four
minutes, and under 10 a minute after. The active side byte read 02
throughout. After a stop the compressor stayed off for at least four
minutes.

#### `80 00 10`

The main controller also sends the request once with direction 80 each time
the power state changes, whether from its own button, its off timer or the
auxiliary controller. Byte 0 is the new power state and byte 14 is 00 where
the ordinary request has 40. No response.

```
80 00 10 01 62 02 19 00 11 00 02 00 00 00 00 00 80 00 00 00 00 00 00
```

### 0x11 temperatures

Request `00 00 11`, 11 bytes:

```
00 00 00 00 00 1b 10 00 00 00 00
```

| Byte | Values | Meaning | Source |
|---|---|---|---|
| 5..6 | 1b 10 | f8.8, 27.06. The main controller's own sensor | seen, P1P2MQTT |

Response `40 00 11`, 13 bytes (8 in P1P2MQTT):

```
00 00 00 00 00 1e 20 00 00 00 00 1b cc
```

| Byte | Values | Meaning | Source |
|---|---|---|---|
| 5..6 | 1e 20 off, 18 xx cooling | f8.8. The indoor unit's return air: 30.1 with the unit off on a hot evening, falling to 24.3 within minutes of cooling starting. P1P2MQTT calls it the inside air intake. The component publishes it as "outdoor intake" | seen |
| 11..12 | 1b cc off, 07..0a cooling | f8.8. Refrigerant at the indoor unit: 27.8 off, 7 to 10 with the compressor running, back to 20 within two minutes of it stopping. The component publishes it as "coolant" | seen |

### 0x12

Request `00 00 12`, 15 bytes. Response `40 00 12`, 7 bytes. Not in
P1P2MQTT.

```
00 08 00 00 35 8f a5 01 00 00 00 00 00 00 00
00 00 03 00 1e c2 00
```

| Byte | Values | Meaning | Source |
|---|---|---|---|
| request 4..7 | 35 8f a5 01 | Byte 6 counts up: a5 to b5 over two hours. Unknown | seen |
| response 2 | 03 | Unknown | |
| response 4..5 | 1e c2 off, 1a xx cooling | f8.8. The same sensor as 0x1F bytes 1..2 | seen, guess |

### 0x15

Request `00 00 15`, 18 bytes, answered with type FF and no payload
(`40 00 ff`).

```
10 00 00 f0 ff ff 00 f0 ff ff 00 f0 ff ff 00 f0 ff ff
```

Four groups of `00 f0 ff ff` after a leading 10. The FF response looks like
"not supported". Not in P1P2MQTT, which has the FF response answering 0x1F
instead.

### 0x18

`80 00 18`, 8 bytes, no response.

```
00 00 00 00 00 00 00 00
```

| Byte | Values | Meaning | Source |
|---|---|---|---|
| 0 | 00, 01 | Unit on, following the power byte by 2 s. P1P2MQTT calls it "heat pump on", but it stays 01 while the compressor is stopped | seen |

### 0x1F

Request `00 00 1f`, no payload. Response `40 00 1f`, 20 bytes. The unit in
P1P2MQTT answers this with FF; this one returns data. With the unit off:

```
00 a8 1e e6 1b 21 ff 23 00 00 00 00 00 00 00 00 02 00 00 80
```

| Byte | Values | Meaning | Source |
|---|---|---|---|
| 0 | 00; 17..32 running | Compressor speed: 0 when stopped, 23 after a start, ramping to 46 to 50 | seen, guess |
| 1..2 | a8 1e off | Fraction first, then degrees: 30.7 off, 27 cooling. Tracks 0x12 response 4..5 | seen, guess |
| 3..4 | e6 1b off | Fraction first: 27.9 off; 33 with the compressor running, 23 a few minutes after it stops | seen, guess |
| 5 | 21 off, 2b..34 on | Whole degrees, rises while running | guess |
| 6 | ff | Unknown | |
| 7 | 23 off, 1f..2d on | Whole degrees | guess |
| 10..11 | 00 00, 08 53..56 | Zero when stopped for a while | |
| 13 | 00; 0a, 1a..38 | A second speed-like value: 0 stopped, 10 just before a start, 26 to 56 running | seen, guess |
| 16 | 02 | Unknown | |
| 19 | 80 | Unknown | |

### 0x20 scan

Request `00 NN 20` for NN 00 to 10, one byte `34`. Only address 00 answers.

Response `40 00 20`, 20 bytes:

```
01 23 b0 00 20 10 20 10 24 00 00 40 2c c7 70 0d 80 14 0f 70
```

| Byte | Values | Meaning | Source |
|---|---|---|---|
| 9..10 | 00 00 | Warning (00 00 none; 01 91 seen on the other unit) | P1P2MQTT |
| others | | Unknown, constant | seen |

### 0xA1 and 0xB1 names

Now and then, once or twice in half an hour.

| Packet | Payload |
|---|---|
| `00 00 a1` | 16 zero bytes |
| `40 00 a1` | 00, then "RZQ100LV1", zero padded |
| `00 00 b1` | 18 zero bytes |
| `40 00 b1` | 18 zero bytes: the indoor unit sends no name |

### `80 80 00`

No payload, no response, once per scan round. Unexplained in P1P2MQTT too.

## Packets to the auxiliary controller

The auxiliary controller must answer these. The responses shown are the
ones this component sends.

### 0x30 and 0x32: joining the bus

When the auxiliary controller starts answering (seen after a reboot with the
unit running), the main controller sends 0x30, then 0x38, 0x39, 0x32, 0x3A,
0x35 and 0x36 within one second, and from then on the normal cycle.

| Packet | Payload | Response |
|---|---|---|
| `00 f0 30` | `00 23 b0 00 20 11 1f 10 00 00 00 2c c7 70 0d 80 14 0f 70 02` | no payload |
| `00 f0 32` | `c0 00 00 00` | `01` |

The 0x30 payload shares most of its bytes with the 0x20 response
(`23 b0 00 20`, `2c c7 70 0d 80 14 0f 70`), as P1P2MQTT guessed. 0x31 was
not sent on this system.

### 0x35 and 0x36 names

At joining, and once or twice in half an hour. Answered with no payload.

| Packet | Payload |
|---|---|
| `00 f0 35` | "RZQ100LV1", zero padded to 19 |
| `00 f0 36` | "5U7/112", zero padded to 19 |

### 0x38 operation control

Request `00 f0 38`, 20 bytes (16 in P1P2MQTT), here with the unit off:

```
00 00 62 02 19 00 31 00 11 00 31 01 00 2a 10 c0 38 18 c7 30
```

| Byte | Values | Meaning | Source |
|---|---|---|---|
| 0 | 00..03 | Power: 00 off, 01 on. When the main controller switches the unit it sends 02 (turning off) or 03 (turning on) for one cycle first, so bit 0 is the state | seen |
| 2 | 60, 62, 67 | Target mode, as 0x10 byte 1. When the main controller changes the mode it sends the new mode with 90 added for one cycle first: f0, f2, f7 | seen |
| 3 | 00, 02 | Active side, as 0x10 byte 2. Not the compressor | seen |
| 4 | 14..1a | Cooling setpoint. Also carried in fan only and dry | seen |
| 5 | 00, 80 | 80 for one cycle when the main controller changes the setpoint | seen |
| 6 | 11, 31, 51 | Cooling fan: low, medium, high. Bit 7 set for one cycle when the main controller changes it (91, b1, d1) | seen |
| 8 | 11 | Heating setpoint, 17 | P1P2MQTT |
| 9 | 00 | 80 for one cycle on a change | P1P2MQTT |
| 10 | 11, 31, 51 | Heating fan, as byte 6. The main controller changes only the fan of the current mode | seen |
| 11 | 01 | Unknown | |
| 13 | 2a | Unknown | |
| 14 | 10 | P1P2MQTT has 00 or 01 here, 01 to confirm clearing an error | |
| 15 | c0 | "Fan mode?" in P1P2MQTT | |
| 16 | 38 | Unknown | |
| 17 | 18, 19 | 19 while the wall controller's display is awake, from a button press until about 30 s after the last | seen |
| 18..19 | c7 30 | Unknown | |

Changing the fan speed from medium to low at the wall controller:

```
00 f0 38 01 00 62 02 19 00 31 00 11 00 31 ...    medium
00 f0 38 01 00 62 02 19 00 91 00 11 00 31 ...    low, flagged
00 f0 38 01 00 62 02 19 00 11 00 11 00 31 ...    low
```

Changing the mode from cool to fan:

```
00 f0 38 01 00 62 02 19 00 31 ...    cool
00 f0 38 01 00 f0 00 19 00 31 ...    fan, marked
00 f0 38 01 00 60 00 19 00 31 ...    fan
```

Response `40 f0 38`, 17 bytes (15 in P1P2MQTT):

```
00 62 19 00 31 00 11 00 31 01 00 00 00 c0 00 00 00
```

| Byte | Meaning |
|---|---|
| 0 | Power, 00 or 01 |
| 1 | Mode |
| 2 | Cooling setpoint |
| 3 | 00; the position of the main controller's setpoint flag |
| 4 | Cooling fan |
| 6 | Heating setpoint |
| 8 | Heating fan |
| 9 | Copy of request byte 11 |
| 13 | Copy of request byte 15, with 20 added when power is on |

A value in the response that differs from the request is adopted by the main
controller on its next request, about half a second later:

| Change | Response bytes | Result |
|---|---|---|
| Off | byte 0 = 00 | Unit off, with no 02 step |
| Cool | byte 0 = 01, byte 1 = 62, byte 3 = 80 | Unit on in cool |
| Setpoint 24 | byte 2 = 18, no flag | Adopted |
| Fan low | bytes 4 and 8 = 91 | Both the cooling and heating fan become 11 |
| Auto | byte 1 = 63, byte 3 = 80 | See below |

P1P2MQTT shows bit 7 clear in response bytes 4 and 8 and does not mention
80 in byte 3. Both are accepted here, and the setpoint was adopted without
any flag, so it is not established that the flags are needed.

#### Auto

This wall controller has an auto mode, but it never appears in its requests.
With its display showing auto the mode byte is 62 (cool) and no packet
differs from plain cool; the controller chooses the side itself. Switching
its display between auto and cool sends nothing.

Mode 63 works in the other direction only. Sent in the response, it puts the
wall controller's display into auto, and its next requests carry f2 and then
62, the side it chose:

```
40 f0 38 01 63 14 80 51 ...    response: auto
00 f0 38 01 00 f2 02 14 ...    request: cool, marked
00 f0 38 01 00 62 02 14 ...    request: cool
```

So the auxiliary controller can set auto but cannot read it back. Setting
cool (62) from the auxiliary while the display is in auto leaves the display
in auto, because cool is already the mode on the bus. Not tried: whether
heat, fan only or dry from the auxiliary takes the display out of auto.

#### Off timer

The wall controller has an off timer, set to 90 minutes on this system. It
starts when the unit is switched on from either controller. When it expires
the requests carry power 02 for one cycle and then 00, the same as the off
button, so the auxiliary controller cannot tell the two apart.

### 0x39 filter

Request `00 f0 39`, 13 zero bytes with the filter clean (11 in P1P2MQTT,
with `03 0f` at 8..9). The component reads byte 6 for the filter alarm;
the alarm was not up, so that is not confirmed here.

Response `40 f0 39`, 5 zero bytes. Byte 0 resets the filter alarm on other
units (00 in one P1P2MQTT document, FF in another); not tried.

### 0x3A

Request `00 f0 3a`, 12 bytes, answered with 8 zero bytes. Not in P1P2MQTT.

```
02 00 00 00 07 00 1e 00 1e 00 80 80
```

Bytes 6 and 8 are whole degrees: both 30 with the unit off; 24 to 25 and 26
to 29 while cooling. Byte 6 follows the return air (0x11 response 5..6).
Byte 8 is not identified.

## Not yet seen

- heat, and a mode change to and from it
- the filter alarm
- the bus powering up from cold, for 0x31
- an error or warning from the unit
