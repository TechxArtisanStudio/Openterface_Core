#ifndef OPENTERFACE_INPUT_H
#define OPENTERFACE_INPUT_H

#include <stddef.h>
#include <stdint.h>

#include "openterface/status.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ── Modifier bitmask ───────────────────────────────────────────────────── */

#define OP_INPUT_MOD_NONE   0x00
#define OP_INPUT_MOD_LCTRL  0x01
#define OP_INPUT_MOD_LSHIFT 0x02
#define OP_INPUT_MOD_LALT   0x04
#define OP_INPUT_MOD_LGUI   0x08
#define OP_INPUT_MOD_RCTRL  0x10
#define OP_INPUT_MOD_RSHIFT 0x20
#define OP_INPUT_MOD_RALT   0x40
#define OP_INPUT_MOD_RGUI   0x80
#define OP_INPUT_MOD_CTRL   OP_INPUT_MOD_LCTRL
#define OP_INPUT_MOD_SHIFT  OP_INPUT_MOD_LSHIFT
#define OP_INPUT_MOD_ALT    OP_INPUT_MOD_LALT
#define OP_INPUT_MOD_GUI    OP_INPUT_MOD_LGUI

/* ── Keyboard builder flags ─────────────────────────────────────────────── */

/** Standard mode: modifiers go directly into the modifier byte. */
#define OP_INPUT_KB_FLAG_NONE       0x00

/** CH9329 workaround: keep only Ctrl/Shift in modifier byte,
 *  expand all modifiers to HID codes (0xE0-0xE7) in key array. */
#define OP_INPUT_KB_FLAG_CH9329_WORKAROUND  0x01

/** Modifier mask for Ctrl/Shift bits (left and right) in modifier byte.
 *  Used by CH9329 workaround to preserve reliable modifiers. */
#define OP_INPUT_MOD_CTRL_SHIFT_MASK  0x33  /* LCtrl|LShift|RCtrl|RShift */

/* ── CH9329 command codes ───────────────────────────────────────────────── */

#define OP_INPUT_CMD_KB       0x02
#define OP_INPUT_CMD_MS_REL   0x05
#define OP_INPUT_CMD_MS_ABS   0x04
#define OP_INPUT_CMD_KB_MEDIA 0x03

/* ── Packet size constants ──────────────────────────────────────────────── */

#define OP_INPUT_PKT_KEYBOARD_SIZE  14  /* 5 header + 8 data + 1 checksum */
#define OP_INPUT_PKT_MOUSE_REL_SIZE 11  /* 5 header + 5 data + 1 checksum */
#define OP_INPUT_PKT_MOUSE_ABS_SIZE 13  /* 5 header + 7 data + 1 checksum */
#define OP_INPUT_PKT_MEDIA_SIZE     10  /* 5 header + 4 data + 1 checksum */
#define OP_INPUT_PKT_APPLE_FN_SIZE   8  /* 5 header + 2 data + 1 checksum */

/* ── Mouse button mask ──────────────────────────────────────────────────── */

#define OP_INPUT_MS_BTN_NONE   0x00
#define OP_INPUT_MS_BTN_LEFT   0x01
#define OP_INPUT_MS_BTN_RIGHT  0x02
#define OP_INPUT_MS_BTN_MIDDLE 0x04
/* Button 4 (Back) / Button 5 (Forward) need the mouse extension; see
 * op_input_build_mouse_rel_ext / op_input_build_mouse_abs_ext. */
#define OP_INPUT_MS_BTN_BACK     0x08
#define OP_INPUT_MS_BTN_FORWARD  0x10
#define OP_INPUT_MS_BTN_BUTTON4  OP_INPUT_MS_BTN_BACK
#define OP_INPUT_MS_BTN_BUTTON5  OP_INPUT_MS_BTN_FORWARD
/* Bits accepted by the extended mouse frames (buttons field is 5 bits). */
#define OP_INPUT_MS_BTN_MASK     0x1F

/* ── Parsed types ───────────────────────────────────────────────────────── */

/** Parsed result from op_input_parse_token() and op_input_macro_parse(). */
typedef struct {
    int hid_code;    /* HID usage code, -1 if invalid */
    int modifiers;   /* Modifier bitmask at time of key recognition */
} op_input_parsed_token_t;

/** UTF-8 byte span describing one raw script token inside the original input. */
typedef struct {
    int start_utf8;
    int length_utf8;
} op_input_script_token_span_t;

/* ── HID lookup API ─────────────────────────────────────────────────────── */

/** Look up a HID usage code by key name (e.g. "Enter", "A", "F1"). */
int op_input_hid_code_from_name(const char *key_name);

/**
 * Map a printable ASCII character to its HID usage code.
 *
 * The mapping is positional and follows the US layout, so every character
 * resolves to the ANSI key that carries it there: the backslash character is
 * 0x31 (Keyboard Backslash) and never 0x64 (Keyboard Non-US Backslash, the
 * ISO 102nd key). A target with another layout still receives these usages
 * and applies its own layout, and callers that want the ISO key look it up by
 * name instead ("IntlBackslash"). Characters outside 0x20 to 0x7E return -1.
 */
int op_input_hid_code_from_char(char c, int *out_needs_shift);

/** Convert a HID usage code to a human-readable label. */
const char *op_input_hid_code_label(int hid_code);

/* ── Token / macro parsing API ──────────────────────────────────────────── */

/** Parse a single token string into a HID code + modifier bitmask. */
op_input_parsed_token_t op_input_parse_token(const char *token);

/** Parse a full macro string with embedded tokens into an array of parsed tokens. */
int op_input_macro_parse(const char *input, op_input_parsed_token_t out[], int max);

/** Tokenize a macro script into raw tag or character spans. */
int op_input_script_tokenize(const char *input, op_input_script_token_span_t out[], int max);

/* ── Packet building API ────────────────────────────────────────────────── */

/** Build a CH9329 keyboard packet.
 *  @param flags  OP_INPUT_KB_FLAG_NONE or OP_INPUT_KB_FLAG_CH9329_WORKAROUND
 */
int op_input_build_keyboard(uint8_t out[OP_INPUT_PKT_KEYBOARD_SIZE],
                             uint8_t modifiers,
                             const uint8_t keys[],
                             int num_keys,
                             uint8_t flags);

/** Build a CH9329 relative-mouse packet (legacy layout).
 *
 *  Payload data[0] is the fixed relative-mode byte (0x01), which stock CH9329
 *  and legacy Openterface firmware expect. Use this builder only when the
 *  target does not advertise the mouse extension (GET_INFO capability bit0,
 *  OP_CH9329_CAP_MOUSE_EXT). */
int op_input_build_mouse_rel(uint8_t out[OP_INPUT_PKT_MOUSE_REL_SIZE],
                              uint8_t buttons,
                              int8_t dx,
                              int8_t dy,
                              int8_t wheel);

/** Build a CH9329 absolute-mouse packet (legacy layout, data[0] = 0x02 mode). */
int op_input_build_mouse_abs(uint8_t out[OP_INPUT_PKT_MOUSE_ABS_SIZE],
                              uint8_t buttons,
                              uint16_t x,
                              uint16_t y,
                              int8_t wheel);

/** Build a CH9329 relative-mouse packet with the mouse extension.
 *
 *  Frame size (OP_INPUT_PKT_MOUSE_REL_SIZE), header, payload length and
 *  checksum are unchanged from the legacy builder. The payload is:
 *    [hpan][buttons][dx][dy][wheel]
 *  where hpan is AC Pan as int8 (positive pans right; 0 = no pan) and
 *  buttons may set bit3 (Button 4 / Back) and bit4 (Button 5 / Forward).
 *  data[0] carries hpan instead of the legacy 0x01 mode byte, so send this
 *  only to firmware advertising OP_CH9329_CAP_MOUSE_EXT. */
int op_input_build_mouse_rel_ext(uint8_t out[OP_INPUT_PKT_MOUSE_REL_SIZE],
                                  uint8_t buttons,
                                  int8_t dx,
                                  int8_t dy,
                                  int8_t wheel,
                                  int8_t hpan);

/** Build a CH9329 absolute-mouse packet with the mouse extension.
 *
 *  Payload is [hpan][buttons][x_lo][x_hi][y_lo][y_hi][wheel]; data[0] carries
 *  AC Pan (int8) instead of the legacy 0x02 mode byte. See
 *  op_input_build_mouse_rel_ext for the capability requirement. */
int op_input_build_mouse_abs_ext(uint8_t out[OP_INPUT_PKT_MOUSE_ABS_SIZE],
                                  uint8_t buttons,
                                  uint16_t x,
                                  uint16_t y,
                                  int8_t wheel,
                                  int8_t hpan);

/** Build a press+release keyboard sequence (two packets consecutively). */
int op_input_build_press_release(uint8_t out[2 * OP_INPUT_PKT_KEYBOARD_SIZE],
                                  uint8_t modifiers,
                                  uint8_t hid_code,
                                  uint8_t flags);

/** Build a CH9329 media/consumer key packet (CMD=0x03).
 *  report_id: 0x01=ACPI, 0x02=Consumer Control
 *  bitmap: 3-byte media key bitmap (for report_id=0x02)
 */
int op_input_build_media(uint8_t out[OP_INPUT_PKT_MEDIA_SIZE],
                          uint8_t report_id,
                          const uint8_t bitmap[3]);

/** Build a CH9329 Apple function row packet (CMD=0x03, Report ID 0x03).
 *  bitmap: 8-bit bitmap for F1-F4 Apple-specific functions
 *    bit0: F1 Display Brightness Decrement (0x0070)
 *    bit1: F2 Display Brightness Increment (0x006F)
 *    bit2: F3 Mission Control (0x029F)
 *    bit3: F4 Launchpad (0x02A2)
 */
int op_input_build_apple_fn(uint8_t out[OP_INPUT_PKT_APPLE_FN_SIZE],
                             uint8_t bitmap);

/* ── Utility API ────────────────────────────────────────────────────────── */

/** Compute the CH9329 checksum for a packet. */
uint8_t op_input_checksum(const uint8_t data[], int len);

/** Format a packet as an uppercase hex string (for debugging). */
void op_input_hex_dump(const uint8_t data[], int len, char out[]);

/* ── Backward compatibility macros (keymod → op_input) ──────────────────── */

#define KM_MOD_NONE   OP_INPUT_MOD_NONE
#define KM_MOD_CTRL   OP_INPUT_MOD_CTRL
#define KM_MOD_SHIFT  OP_INPUT_MOD_SHIFT
#define KM_MOD_ALT    OP_INPUT_MOD_ALT
#define KM_MOD_GUI    OP_INPUT_MOD_GUI
#define KM_CMD_KB       OP_INPUT_CMD_KB
#define KM_CMD_MS_REL   OP_INPUT_CMD_MS_REL
#define KM_CMD_MS_ABS   OP_INPUT_CMD_MS_ABS
#define KM_PKT_KEYBOARD_SIZE  OP_INPUT_PKT_KEYBOARD_SIZE
#define KM_PKT_MOUSE_REL_SIZE OP_INPUT_PKT_MOUSE_REL_SIZE
#define KM_PKT_MOUSE_ABS_SIZE OP_INPUT_PKT_MOUSE_ABS_SIZE
#define KM_MS_BTN_NONE   OP_INPUT_MS_BTN_NONE
#define KM_MS_BTN_LEFT   OP_INPUT_MS_BTN_LEFT
#define KM_MS_BTN_RIGHT  OP_INPUT_MS_BTN_RIGHT
#define KM_MS_BTN_MIDDLE OP_INPUT_MS_BTN_MIDDLE
#define KM_MS_BTN_BACK   OP_INPUT_MS_BTN_BACK
#define KM_MS_BTN_FORWARD OP_INPUT_MS_BTN_FORWARD

typedef op_input_parsed_token_t   km_parsed_token_t;
typedef op_input_script_token_span_t km_script_token_span_t;

#define km_hid_code             op_input_hid_code_from_name
#define km_hid_code_for_char    op_input_hid_code_from_char
#define km_hid_code_label       op_input_hid_code_label
#define km_build_keyboard       op_input_build_keyboard
#define km_build_mouse_rel      op_input_build_mouse_rel
#define km_build_mouse_abs      op_input_build_mouse_abs
#define km_build_mouse_rel_ext  op_input_build_mouse_rel_ext
#define km_build_mouse_abs_ext  op_input_build_mouse_abs_ext
#define km_build_press_release  op_input_build_press_release
#define km_parse_token          op_input_parse_token
#define km_parse_macro          op_input_macro_parse
#define km_tokenize_script      op_input_script_tokenize
#define km_checksum             op_input_checksum
#define km_hex_dump             op_input_hex_dump

#ifdef __cplusplus
}
#endif

#endif /* OPENTERFACE_INPUT_H */
