/*
 * The MIT License (MIT)
 *
 * Copyright (c) 2020 Yihui Xiong for Makerdiary
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 * THE SOFTWARE.
 */

#ifndef _MESH_TRACKER_X1_H
#define _MESH_TRACKER_X1_H

#define _PINNUM(port, pin)    ((port)*32 + (pin))

/*------------------------------------------------------------------*/
/* LED
 *------------------------------------------------------------------*/
/* The X1 carries an RGB LED. LEDS_NUMBER stays 0, so the PWM status LED and its
 * blink patterns are not used: wiring the pins up as this repo's RGB status LED
 * (LED_RGB_RED_PIN / _GREEN_PIN / _BLUE_PIN) is not a one-line change, because
 * no board in the tree defines LED_RGB_RED_PIN today, so led_pwm_duty_cycle()'s
 * output polarity is unexercised, and led_pwm_teardown() is gated on
 * LEDS_NUMBER > 0 -- it would leave PWM0 owning P0.3/24/28 at app jump and kill
 * the application's own LEDs.
 *
 * LED_DFU_GPIO lights the LED with plain GPIO writes instead (see boards.c):
 * solid white while in USB DFU, as Seeed's factory bootloader does, and solid
 * blue while in BLE OTA DFU. board_teardown() returns every pin to its reset
 * state before the application starts, so nothing is left to release. */
#define LEDS_NUMBER           0
#define LED_RED_PIN           _PINNUM(0, 3)   // Red
#define LED_GREEN_PIN         _PINNUM(0, 24)  // Green
#define LED_BLUE_PIN          _PINNUM(0, 28)  // Blue
#define LED_STATE_ON          1
#define LED_DFU_GPIO

/*------------------------------------------------------------------*/
/* BUTTON
 *------------------------------------------------------------------*/
/* P0.18 is RESET and is not usable as a DFU button, so double-reset entry is
 * unavailable and the primary button is the only way into DFU. A momentary
 * press belongs to the application, so this board opts into the hold-to-enter
 * scheme instead (see BUTTON_DFU_HOLD in src/main.c).
 *
 * BUTTON_2 exists only to satisfy the BUTTONS_NUMBER >= 2 check in boards.h and
 * aliases BUTTON_1, as wio_tracker_l1 and wismesh_tag do. Pointing it at P0.18
 * would keep BUTTON_PULL's pulldown off nRESET, and since the pull is a
 * pulldown, button_pressed() is active high and P0.18 sits high -- a FRESET read
 * would be permanently true. Nothing reads FRESET on this board today (the
 * BUTTON_DFU_HOLD branch compiles those reads out), so this is defensive. */
#define BUTTONS_NUMBER        2
#define BUTTON_1              _PINNUM(0, 6)  // Primary Button
#define BUTTON_2              BUTTON_1       // no usable second button, P0.18 is RESET
#define BUTTON_PULL           NRF_GPIO_PIN_PULLDOWN

/* Hold the primary button through boot and release it on the stage you want
 * (see the staged hold in src/main.c). The LED shows the stage, and the stages
 * are the same with or without USB power:
 *   released before 3 s          LED off     boot the application
 *   released from 3 s to 6 s     LED white   UF2 DFU
 *   released from 6 s to 9 s     LED blue    BLE OTA DFU
 *   still held at 9 s            LED off     boot the application
 * The application wakes from System OFF on this button, so a long press to
 * power on can land in a DFU stage by accident. UF2 DFU with no host ends after
 * 3 s; BLE OTA DFU entered this way ends after BUTTON_DFU_OTA_WAIT_MS, or on a
 * button press, unless a phone connects first. */
#define BUTTON_DFU_HOLD           BUTTON_1
#define BUTTON_DFU_HOLD_MS        3000
#define BUTTON_DFU_HOLD_OTA_MS    6000
#define BUTTON_DFU_HOLD_CANCEL_MS 9000
#define BUTTON_DFU_OTA_WAIT_MS    60000

/* With no RESET button there is also no way to reset out of UF2 mode once in
 * it, and the host just re-mounts the drive if we stay enumerated. Ejecting the
 * drive therefore leaves DFU and boots the application. */
#define UF2_EXIT_ON_EJECT

//--------------------------------------------------------------------+
// BLE OTA
//--------------------------------------------------------------------+
#define BLEDIS_MANUFACTURER   "Seeed Studio"
#define BLEDIS_MODEL          "MeshTracker-X1"

//--------------------------------------------------------------------+
// USB
//--------------------------------------------------------------------+
#define USB_DESC_VID            0x2886
#define USB_DESC_UF2_PID        0x0057
#define USB_DESC_CDC_ONLY_PID   0x0057

//--------------------------------------------------------------------+
// UF2
//--------------------------------------------------------------------+
#define UF2_PRODUCT_NAME        "Seeed MeshTracker-X1 for Meshtastic"
#define UF2_VOLUME_LABEL        "X1"
#define UF2_BOARD_ID            "nRF52840-MeshTracker-X1"
#define UF2_INDEX_URL           "https://wiki.seeedstudio.com/meshtracker_x1_node"


#endif /* _MESH_TRACKER_X1_H */
