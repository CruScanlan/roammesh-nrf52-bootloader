# MeshTracker X1: DFU button gesture spec

**Status: agreed with the owner, 24 November 2026. Implemented for `mesh_tracker_x1` and run on one X1 on 8 December 2026: acceptance tests 1, 2, 3, 5, 6, 9, 10 and 11 pass; 4, 7 and 8 have not been run. See Test results.** The owner's choices are listed under Decisions. Whether to offer this upstream is deferred.

## Goal

One button gesture on the X1 that reaches either update mode, with or without a cable:

- **USB DFU** (UF2 drive and serial DFU), for a computer.
- **Bluetooth DFU** (Legacy DFU over BLE, advertising as `MTX1_DFU`), for a phone.

The main case it must solve: firmware that is installed and valid but broken, so it cannot ask the bootloader for an update itself.

## Scope

- Repo: `roammesh-nrf52-bootloader`, on top of `x1-dfu-led` (Meshtastic bootloader 2.6.1 plus the X1 DFU LED patch).
- Board: `mesh_tracker_x1` only, behind a board option. Every other board's binary must be unchanged.
- The two modes themselves are the existing ones. Only how the button selects between them changes.

## Background facts

| Fact | Source |
| --- | --- |
| The bootloader reads the button only during a restart. Once firmware runs, the button is the firmware's. | 2.6.1 `check_dfu_mode()` |
| A press wakes the X1 from power-off, and that wake is a restart. | MeshCore X1 board code; 2.6.1 comments |
| On the stock Seeed bootloader, on battery, one continuous hold from off lit the white LED at about 3 s and then booted MeshCore with no computer attached. Press, release, then hold did not enter DFU. | Owner's hardware test, 24 Nov 2026 |
| In 2.6.1 today, the hold enters USB DFU at 3 s. With no computer it boots the firmware 3 s later. There is no button route to Bluetooth DFU. | 2.6.1 source; not yet tested on hardware |
| Holding the button while plugging in USB power forces a restart in hardware. | Seeed's docs |

## Behaviour

### The gesture: hold until the colour you want

The user holds the button through a restart and keeps holding. The LED steps through stages. **The stage showing when the button is released decides what happens.**

| Hold time | LED | On release |
| --- | --- | --- |
| 0 to 3 s | Off | Normal boot |
| 3 to 6 s | White | USB DFU |
| 6 to 9 s | Blue | Bluetooth DFU |
| 9 s or more | Off | Normal boot (cancel) |

- The steps are the same with or without USB power.
- The hold must be continuous from the restart. A release before 3 s boots the firmware at once, as today.
- At 9 s the bootloader stops waiting and boots, even if the button is still down, so a stuck or squashed button cannot hold the radio in the bootloader.

### USB DFU (released in white)

- Same as today's button-entered USB DFU: UF2 drive and serial DFU, white LED.
- If no computer enumerates within 3 s, boot the firmware. This matches 2.6.1 today and what the owner saw on stock. Bluetooth has its own stage, so there is no fallback to it.
- Ejecting the drive boots the firmware, as today.

### Bluetooth DFU (released in blue)

- Same as today's Bluetooth DFU: advertises as `MTX1_DFU`, blue LED, accepts a Legacy DFU transfer.
- Available with or without USB power. This is what lets a power bank rescue hung firmware: hold while plugging in, keep holding to blue, release.
- If no phone connects within 60 s, boot the firmware. Today's wait is 6 minutes, which after an accidental long press looks like a radio that will not turn on.
- While waiting with no phone connected, a single button press boots the firmware.
- Once a phone has connected, the existing rules apply: 6 minutes of inactivity boots valid firmware, and a failed transfer leaves the radio waiting for a retry.

### No valid firmware

Unchanged from 2.6.1: USB drive on a computer, Bluetooth DFU on battery or a charger. The gesture still works and overrides that choice.

### Entries that do not use the button

Unchanged: firmware-requested Bluetooth DFU, firmware-requested USB DFU, and the flag firmware sets before powering off.

## What the user sees in ordinary use

| Action | Result |
| --- | --- |
| Short press to turn on | Boots at once |
| Holds too long turning on, releases in white | White LED, then boots about 3 s later |
| Holds too long, releases in blue | Blue LED; boots after 60 s, or at once on a press |
| Holds 9 s or more | LED goes off, boots |

## Out of scope

- Offering USB and Bluetooth at the same time. Assessed as feasible only for the waiting phase and too risky to trial on a radio with no debug access.
- Tap patterns, cable-unplug switching, and Bluetooth windows after abnormal restarts.
- Firmware-side recovery: watchdog, failed-boot counter, rollback, dual-bank. These belong to the firmware fork.
- Other single-button boards (T1000-E). Could follow later.

## Safety requirements

- A hold released in white with a computer attached must always reach the USB drive. That is the recovery path for everything else, so it is the first thing tested after flashing.
- USB and the Bluetooth stack are never running together. Each mode starts from the bootloader's existing single-mode path.
- The change is confined to the button decision at boot and the Bluetooth wait's exit rules. The press-to-exit poll is the only new code that runs while the Bluetooth stack is active, so it gets its own test (6).
- Flash order on hardware: official 2.6.1 first, then the LED patch, then this change, one at a time.

## Acceptance tests (on the X1)

Run each with working firmware installed unless stated.

1. On battery, from off: release before 3 s, in white, in blue, and after 9 s. Each gives the result in the table.
2. On a computer: hold while plugging in, release in white. The drive mounts.
3. On a computer: release in blue. Bluetooth DFU starts and the drive does not appear.
4. On a power bank: hold while plugging in, release in blue. Bluetooth DFU starts.
5. From blue, complete a firmware update from a phone. The new firmware boots.
6. From blue with no phone: boots after 60 s; a single press boots at once.
7. Interrupt a Bluetooth transfer. The radio waits for a retry and a second attempt succeeds.
8. With no firmware installed: the gesture still selects each mode.
9. Short press at power-on boots with no visible delay.
10. A T1000-E build is byte-identical with and without the change.
11. The X1 image still fits the 38 KB bootloader region.

## Test results

Run on 8 December 2026 on one MeshTracker X1 with Meshtastic 2.8.3.65961e2 installed and bootloader `2.6.1-rm1-1-g365e9ae`, installed by UF2 over `2.6.1-rm1`. The owner worked the button and watched the LED. A Linux computer watched the radio's USB enumeration and Bluetooth advertising.

| # | Result | Evidence |
| --- | --- | --- |
| 1 | Pass | On battery from off: a 2 s hold booted; release in white booted after the UF2 wait and never advertised as `MTX1_DFU`; release in blue advertised as `MTX1_DFU` and a press booted the firmware; a hold past 9 s booted. |
| 2 | Pass | Release in white on a computer: the drive mounted and `INFO_UF2.TXT` was read from it. |
| 3 | Pass | Release in blue on a computer: `MTX1_DFU` advertised at the application's address plus one, and no USB device enumerated. |
| 4 | Not run | |
| 5 | Pass, with a computer as the client | From blue, `tools/ble_legacy_dfu.py flash` sent Meshtastic 2.8.3.65961e2 (518,840 bytes) in 360 s; the bootloader validated it and the firmware booted. Not tried from a phone. |
| 6 | Pass | With no client: firmware back on USB 60.4 s after `MTX1_DFU` was first seen. With one press about 9 s in: back after 9.1 s. |
| 7 | Not run on this build | It passed on `2.6.1-rm1`, entered from the application rather than the button. |
| 8 | Not run | |
| 9 | Pass | A short press from off booted with no bootloader LED. |
| 10 | Pass | `t1000_e` update UF2 has the same SHA-256 with and without the change (fixed version string and build date). |
| 11 | Pass | 33,632 bytes of the 38 KB region. |

Notes from the run:

- The 60 s limit and press-to-exit apply only while an application is installed. With none there is nothing to boot, so the wait stays, as in 2.6.1.
- A press ends the Bluetooth wait once the button has been seen up for about 200 ms and then down for about 100 ms, so the release that selected blue does not count.
- Meshtastic 2.8.3 ignores its own power-off hold for the first 30 s after boot, and powers off on release. A power-off that seems not to work straight after a boot is the firmware, not the bootloader.

## Decisions

Chosen by the owner on 24 November 2026.

| # | Question | Decision |
| --- | --- | --- |
| 1 | Stage timings | White at 3 s, blue at 6 s, cancel at 9 s |
| 2 | USB DFU with no computer | Boot the firmware after 3 s; no fallback to Bluetooth |
| 3 | Bluetooth wait with no phone | 60 s, then boot the firmware |
| 4 | Press to exit the Bluetooth wait | Yes, a single press boots the firmware |
| 5 | Button still down at the cancel point | Boot at once |
| 6 | Unpaired, unsigned Bluetooth DFU after a button entry | Accepted for the first version. It needs a deliberate physical gesture and the window is 60 s. Signing belongs to the firmware fork. |
| 7 | Buzzer beep at each stage change | Not in the first version |
| 8 | Offer upstream to Meshtastic | Deferred until proven on hardware |

Each stage is 3 s long, so the user has 3 s to see a colour and release.
