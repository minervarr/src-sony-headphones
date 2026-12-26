/* Typed readers (and a few builders) for the V1 table-1 / table-2 messages the WH-1000XM4 speaks.
 * Layouts are DERIVED FROM THE APP'S CLASSES (em0.*, gm0.*) and checked against bytes captured from a real XM4
 * (test_core/test_xm4.c, work_device/). Every parser validates length and return SONY_ERR_ARG on any malformed input, never reads out of range. */
#ifndef SONY_V1_H
#define SONY_V1_H

#include <stddef.h>
#include <stdint.h>
#include "sony/sony_frame.h"

/* CONNECT_RET_PROTOCOL_INFO, V1 layout (em0.m2): 01 type vh vl. */
sony_status sony_v1_parse_protocol_info(const uint8_t *p, size_t len, uint16_t *version);

/* CONNECT_RET_CAPABILITY_INFO (em0.v1): 03 type n len str[len]. str is copied NUL terminated into out (cap incl. NUL). */
sony_status sony_v1_parse_capability_info(const uint8_t *p, size_t len, uint8_t *n_out, char *str, size_t cap);

/* CONNECT_RET_DEVICE_INFO (em0.y1) for the string kinds: 05 type len str[len]. kind_out = type (1 model, 2 firmware, 4 guide list). */
sony_status sony_v1_parse_device_info_string(const uint8_t *p, size_t len, uint8_t *kind_out, char *str, size_t cap);
/* Device info type 3 (series and colour): 05 03 series colour. */
sony_status sony_v1_parse_device_info_series(const uint8_t *p, size_t len, uint8_t *series, uint8_t *color);

/* CONNECT_RET_SUPPORT_FUNCTION (em0.s2): 07 type n ids[n]. Returns the count copied (<= cap) in *n_out. */
sony_status sony_v1_parse_support_function(const uint8_t *p, size_t len, uint8_t *ids, size_t cap, size_t *n_out);
int sony_v1_function_supported(const uint8_t *ids, size_t n, uint8_t function_type);

/* COMMON_RET_BATTERY_LEVEL type BATTERY (em0.t1/gm0.g): 11 00 level charging. charging: 0 not, 1 charging, 0xF0 unknown. */
sony_status sony_v1_parse_battery(const uint8_t *p, size_t len, uint8_t *level, uint8_t *charging);

/* COMMON_RET_AUDIO_CODEC (em0.q1): 19 type codec. COMMON_RET_UPSCALING_EFFECT (em0.y2): 15 type effect_type status. */
sony_status sony_v1_parse_audio_codec(const uint8_t *p, size_t len, uint8_t *codec);
sony_status sony_v1_parse_upscaling_effect(const uint8_t *p, size_t len, uint8_t *effect_type, uint8_t *status);

/* NCASM_RET_STATUS (em0.f2): 63 type status. */
sony_status sony_v1_parse_ncasm_status(const uint8_t *p, size_t len, uint8_t *type, uint8_t *status);

/* NCASM_RET_PARAM type 02 NC+ASM mode (em0.e2 / gm0.z): 67 02 effect nc_setting_type nc_value asm_setting_type asm_id asm_level. */
typedef struct { uint8_t effect, nc_setting_type, nc_value, asm_setting_type, asm_id, asm_level; } sony_v1_ncasm;
sony_status sony_v1_parse_ncasm_param(const uint8_t *p, size_t len, sony_v1_ncasm *out);
/* Builds NCASM_SET_PARAM type 02: 68 02 + the six fields (8 bytes). */
size_t sony_v1_build_ncasm_set(const sony_v1_ncasm *v, uint8_t out[8]);

/* EQEBB_RET_PARAM type 01 preset EQ (em0.b2 / gm0.r): 57 type preset n bands[n]. */
typedef struct { uint8_t type, preset, nbands, bands[16]; } sony_v1_eq;
sony_status sony_v1_parse_eq_param(const uint8_t *p, size_t len, sony_v1_eq *out);

/* AUDIO_RET_PARAM type 01 connection mode (em0.r1 / gm0.j): E7 01 setting_type value. value: 0 sound quality priority, 1 connection priority. */
sony_status sony_v1_parse_connection_mode(const uint8_t *p, size_t len, uint8_t *setting_type, uint8_t *value);
/* SYSTEM_RET_PARAM type 05 smart talking mode (em0.v2 / jm0.c): F7 05 setting_type value (0 off, 1 on). */
sony_status sony_v1_parse_smart_talking(const uint8_t *p, size_t len, uint8_t *setting_type, uint8_t *value);
/* SYSTEM_RET_PARAM type 06 assignable settings (em0.v2 / gm0.d): F7 06 n presets[n]. preset 0 ambient sound control, 0x10 volume, 0x20 playback, 0x30.. voice assistant, 0xFF none. */
sony_status sony_v1_parse_assignable(const uint8_t *p, size_t len, uint8_t *presets, size_t cap, size_t *n_out);
/* GENERAL_SETTING_RET_PARAM (fm0.g / im0.a), boolean kind: D7 setting(0xD1,0xD2,0xD3) kind value. Returns kind in *kind (1 = boolean). */
sony_status sony_v1_parse_general_setting_bool(const uint8_t *p, size_t len, uint8_t *setting, uint8_t *kind, uint8_t *value);
/* PLAY_RET_STATUS (em0.l2): A3 type common_status playback (0 unsettled, 1 play, 2 pause, 3 stop). */
sony_status sony_v1_parse_play_status(const uint8_t *p, size_t len, uint8_t *common_status, uint8_t *playback);
/* OPT_RET_PARAM (em0.h2): 87 type out = {personal_measure_type, personal_value, barometric_measure_type, barometric_value}. */
sony_status sony_v1_parse_optimizer_param(const uint8_t *p, size_t len, uint8_t out[4]);
/* Table 2 (data type 14) VOICE_GUIDANCE_RET_STATUS: 43 01 status_type value (status_type 1 on/off, 2 language) and
 * VOICE_GUIDANCE_RET_PARAM: 47 01 detail_type value. (layout from the frames only: classes mm0.r/mm0.j are abstract in the library.) */
sony_status sony_v1_parse_voice_guidance_status(const uint8_t *p, size_t len, uint8_t *status_type, uint8_t *value);
sony_status sony_v1_parse_voice_guidance_param(const uint8_t *p, size_t len, uint8_t *detail_type, uint8_t *value);

/* ---- Writes proven on the real XM4 (2026-12-25, work_device t7 sessions): each was sent, read back, and restored. ---- */
/* Ambient sound ON at level 2..20 (reference serializer layout): 68 02 11 01 00 01 asm_id level. asm_id 0 normal, 1 voice. Returns 8, or 0 if level is out of 2..20. */
size_t sony_v1_build_ambient_on(uint8_t asm_id, uint8_t level, uint8_t out[8]);
/* Restore/enable the noise-cancelling state seen on the device: 68 02 01 02 02 01 asm_id 00 (NC dual, ambient level 0). */
size_t sony_v1_build_nc_dual(uint8_t asm_id, uint8_t out[8]);
/* NC and ambient both off, exactly the state the XM4 reported when idle: 68 02 00 02 00 01 asm_id 00. Returns 8 (0 if asm_id > 1). */
size_t sony_v1_build_nc_off(uint8_t asm_id, uint8_t out[8]);
/* Equaliser preset (no band data), reference layout: 58 01 preset 00. preset ids: 0 off, 1 rock, 2 pop, ... 0x10 bright ... (EqPresetId). Returns 4. */
size_t sony_v1_build_eq_preset(uint8_t preset, uint8_t out[4]);

/* More writes proven live on the XM4 (sessions t7g, t7h, t7j, t7l, t7m), each read back and restored. All return the length. */
size_t sony_v1_build_smart_talking(uint8_t on, uint8_t out[4]);          /* F8 05 01 on   (reference layout; the app-class layout 05 00 on did not act) */
size_t sony_v1_build_connection_mode(uint8_t connection_priority, uint8_t out[4]); /* E8 01 00 v */
size_t sony_v1_build_touch_panel(uint8_t on, uint8_t out[4]);            /* D8 D1 01 on */
size_t sony_v1_build_assignable(uint8_t preset, uint8_t out[4]);         /* F8 06 01 preset (one button entry) */
size_t sony_v1_build_voice_guidance(uint8_t on, uint8_t out[4]);         /* TABLE 2 (data type 14): 48 01 01 on */

/* Upscaling (DSEE) setting, app class gm0.y0: AUDIO_SET_PARAM E8 02 setting_type(0 AUTO_OFF) value(0 OFF, 1 AUTO). Read back with E6 02 -> E7 02 type value. */
size_t sony_v1_build_dsee(uint8_t automatic, uint8_t out[4]);
/* General setting D2 (multipoint) write, as the official app sends it: D8 D2 01 v (v 0/1). Returns 0 if v is out of range. */
size_t sony_v1_build_multipoint(uint8_t on, uint8_t out[4]);
/* ALERT_SET_STATUS as the app sends it (94 01 00). Meaning of the alert group is NOT understood; byte-exact only. */
size_t sony_v1_build_alert_status(uint8_t out[3]);
sony_status sony_v1_parse_dsee(const uint8_t *p, size_t len, uint8_t *value);

/* Equaliser with explicit bands (custom preset 0xA0, user slots 0xA1..): 58 01 preset n bands[n]; XM4 reports 6 bands, 10 = 0 dB step offset (observed). Returns length or 0 if n > 16. */
/* Custom EQ exactly as the official app writes it (phone capture m18, confirmed on the device): 58 01 FF 06 cb b400 b1k b2.5k b6.3k b16k,
 * each value = dB + 10 (0x0A = 0 dB, range -10..+10); the headphone stores it as preset A0 (custom 1). Preset 0xA0 in the write is ignored. Returns 0 if a value is out of range. */
size_t sony_v1_build_eq_custom(const int8_t db[6], uint8_t out[10]);
size_t sony_v1_build_eq_bands(uint8_t preset, const uint8_t *bands, uint8_t n, uint8_t out[20]);

/* Smart talking options (SYSTEM extended param, app classes em0.u2/q3/g0 and jm0.b): read FA 05 -> FB 05 detail sens voice time;
 * write FC 05 detail sens voice time (detail 0). sens 0 auto, 1 high, 2 low; voice 0 off, 1 on; time 0 fast, 1 mid, 2 slow, 3 none. */
typedef struct { uint8_t detail, sensitivity, voice, mode_out_time; } sony_v1_smart_options;
sony_status sony_v1_parse_smart_options(const uint8_t *p, size_t len, sony_v1_smart_options *out);
size_t sony_v1_build_smart_options(const sony_v1_smart_options *v, uint8_t out[6]);

/* Capability answers (all from bytes captured on the XM4; layouts from the app's classes em0.g2/j2/z1/d2/p1/t2). */
typedef struct { uint8_t type, personal_type, personal_v, baro_type, baro_v; } sony_v1_cap_optimizer;      /* 81 type n pt pv bt bv */
sony_status sony_v1_parse_cap_optimizer(const uint8_t *p, size_t len, sony_v1_cap_optimizer *out);
typedef struct { uint8_t supported_mask, control_type, metadata_type; } sony_v1_cap_play;                     /* A1 01 mask ct mt */
sony_status sony_v1_parse_cap_play(const uint8_t *p, size_t len, sony_v1_cap_play *out);
typedef struct { uint8_t bands, steps, npresets, presets[16]; } sony_v1_cap_eq;                              /* 51 type bands steps n {id, namelen, name}* (names must be empty) */
sony_status sony_v1_parse_cap_eq(const uint8_t *p, size_t len, sony_v1_cap_eq *out);
typedef struct { uint8_t setting_type, asm_setting_type, nids, ids[4], steps[4]; } sony_v1_cap_ncasm;        /* 61 02 st int ast n {id, steps}* */
sony_status sony_v1_parse_cap_ncasm(const uint8_t *p, size_t len, sony_v1_cap_ncasm *out);
sony_status sony_v1_parse_cap_smart_talking(const uint8_t *p, size_t len, uint8_t *setting_type, uint8_t *preview, uint8_t *detail); /* F1 05 st preview detail ... */
sony_status sony_v1_parse_cap_connection_mode(const uint8_t *p, size_t len, uint8_t *setting_type);                              /* E1 01 st */
sony_status sony_v1_parse_cap_upscaling(const uint8_t *p, size_t len, uint8_t *upscaling_type, uint8_t *setting_type);          /* E1 02 ut st */
/* GENERAL_SETTING_RET_CAPABILITY (fm0.f): D1 setting format len title[len] ..., value kind after the strings is not parsed. Returns the first string. */
sony_status sony_v1_parse_cap_general_setting(const uint8_t *p, size_t len, uint8_t *setting, char *title, size_t cap);
/* Table 2 VOICE_GUIDANCE_RET_CAPABILITY (mm0.i validator): 41 01 supports_switch supports_language n ids[n]. */
sony_status sony_v1_parse_cap_voice_guidance(const uint8_t *p, size_t len, uint8_t *ids, size_t cap, size_t *n_out);

/* Table 2 PERIPHERAL (multipoint) answers, data type 14. Capability 31 01 a b c (lm0.g validator: id, length > 1; values not decoded: observed 08 02 01);
 * status 33 type a b (lm0.i validator: 4 bytes, type known). Read-only. */
sony_status sony_v1_parse_peripheral_capability(const uint8_t *p, size_t len, uint8_t *type, uint8_t *vals, size_t cap, size_t *n_out);
sony_status sony_v1_parse_peripheral_status(const uint8_t *p, size_t len, uint8_t *type, uint8_t *a, uint8_t *b);

/* SYSTEM_RET_CAPABILITY type 06 assignable settings (em0.t2.b / hm0.c, hm0.b, hm0.d, hm0.a):
 * F1 06 nkeys { key keytype default_preset npresets { preset nactions { action function }* }* }*.  The whole payload must be consumed exactly. */
typedef struct { uint8_t preset, nactions, action[8], function[8]; } sony_v1_cap_preset;
typedef struct { uint8_t key, key_type, default_preset, npresets; sony_v1_cap_preset presets[8]; } sony_v1_cap_key;
typedef struct { uint8_t nkeys; sony_v1_cap_key keys[2]; } sony_v1_cap_assignable;
sony_status sony_v1_parse_cap_assignable(const uint8_t *p, size_t len, sony_v1_cap_assignable *out);

/* SYSTEM_RET_PARAM type 02 power saving mode (gm0.h0): F7 02 setting_type value. Read-only; XM4 answered F7 02 00 01 (measured, session t7s). */
sony_status sony_v1_parse_power_saving(const uint8_t *p, size_t len, uint8_t *setting_type, uint8_t *value);

/* Power saving mode write (measured live, sessions m7a/m7b): F8 02 00 v, notify F9 02 00 v, read F6 02 -> F7 02 00 v. */
size_t sony_v1_build_power_saving(uint8_t on, uint8_t out[4]);

/* NC optimizer control (measured live, sessions m7p/m7r): start 84 01 00 01, cancel 84 01 00 00; the device notifies 85 01 s p and F5 05,
 * status read 82 01 -> 83 01 s p (00 00 idle, 01 01 running). The optimizer switches NC on while it runs. */
size_t sony_v1_build_optimizer_control(uint8_t start, uint8_t out[4]);
sony_status sony_v1_parse_optimizer_status(const uint8_t *p, size_t len, uint8_t *status, uint8_t *progress);

/* System parameter type 03 = CONTROL_BY_WEARING and type 04 = AUTO_POWER_OFF (names and layouts from the V1 SystemInquiredType, ControlByWearing* and
 * AutoPowerOff* classes of app 10.4.2; 13.4.0 lost these constants; behaviour measured live on the XM4, sessions m8c-m8f, m9).
 * wearing: F6 03 -> F7 03 00 v, write F8 03 00 v (0 off, 1 on), notify F9 03.
 * auto power off: F6 04 -> F7 04 01 active time, write F8 04 01 active time. active 0x10 = power off when removed from the ears, 0x11 = disabled
 * (the XM4 capability F1 04 02 10 11 offers only these two); time is the selected time id (0 = 5 min) and is unused for these two. */
size_t sony_v1_build_wearing_control(uint8_t on, uint8_t out[4]);
size_t sony_v1_build_auto_power_off(uint8_t active, uint8_t out[5]);
sony_status sony_v1_parse_wearing_control(const uint8_t *p, size_t len, uint8_t *on);
sony_status sony_v1_parse_auto_power_off(const uint8_t *p, size_t len, uint8_t *active, uint8_t *time_id);
/* Capability answers: F1 03 setting_type; F1 04 n ids[n]. */
sony_status sony_v1_parse_cap_wearing(const uint8_t *p, size_t len, uint8_t *setting_type);
sony_status sony_v1_parse_cap_auto_power_off(const uint8_t *p, size_t len, uint8_t *ids, size_t cap, size_t *n_out);

/* Reads seen in the official app's Bluetooth log (phone capture m11); layouts from em0.x2/u1/a2/k2 and gm0.x0/u0/q/d0/f0.
 * UPDT_RET_PARAM (read-only; "UPDT" is the update area, nothing here ever writes it): 37 type len ascii, or 37 type value for single-byte types. */
sony_status sony_v1_parse_updt_string(const uint8_t *p, size_t len, uint8_t *type, char *out, size_t cap);
sony_status sony_v1_parse_updt_byte(const uint8_t *p, size_t len, uint8_t *type, uint8_t *value);
/* COMMON_RET_BLUETOOTH_DEVICE_INFO: 1D type len ascii (the ascii is a device address). */
sony_status sony_v1_parse_bt_device_info(const uint8_t *p, size_t len, uint8_t *type, char *out, size_t cap);
/* EQEBB_RET_EXTENDED_INFO: 5B type n { band_type, value_hi, value_lo }* */
typedef struct { uint8_t type, n, band_type[16]; uint16_t value[16]; } sony_v1_eq_ext;
sony_status sony_v1_parse_eq_ext(const uint8_t *p, size_t len, sony_v1_eq_ext *out);
/* PLAY_RET_PARAM: A7 01 data_type name_status len text (text types) or A7 01 20 volume. */
sony_status sony_v1_parse_play_text(const uint8_t *p, size_t len, uint8_t *data_type, uint8_t *name_status, char *out, size_t cap);
sony_status sony_v1_parse_play_volume(const uint8_t *p, size_t len, uint8_t *volume);

/* Table 2 PERIPHERAL_RET_PARAM type 01, pairing device management (read only; this code never writes the pairing list). Layout from app 10.4.2 (kp.h; 13.4.0 lost the body):
 * 37 01 count { address[17] ascii, status, name_len (1..128), name }* playback_device.  The XM4 answers it with multipoint on (phone capture m11). */
typedef struct { char address[18]; uint8_t status; char name[129]; } sony_v1_paired_device;
sony_status sony_v1_parse_paired_devices(const uint8_t *p, size_t len, sony_v1_paired_device *out, size_t cap, size_t *n_out, uint8_t *playback_device);

/* Status replies that carry one CommonStatus byte (0 ENABLE, 1 DISABLE): 53 EQ, D3 general setting, E3 audio, F3 system types 0..4.
 * System types 5 and 6 (F3 05 .., F3 06 ..) carry extra bytes that are NOT understood and are rejected here. */
sony_status sony_v1_parse_common_status(const uint8_t *p, size_t len, uint8_t *id, uint8_t *type, uint8_t *status);
/* System status of smart talking: F3 05 status effect (status 0 ENABLE/1 DISABLE; effect 0 NOT_ACTIVE, 1 ACTIVE). Layout from em0.w2 + jm0.e. */
sony_status sony_v1_parse_smart_talking_status(const uint8_t *p, size_t len, uint8_t *status, uint8_t *effect_active);
/* System status of assignable settings: F3 06 n status[n]. Layout from em0.w2 + gm0.e. */
sony_status sony_v1_parse_assignable_status(const uint8_t *p, size_t len, uint8_t *status, size_t cap, size_t *n_out);
/* ALERT: the headphone sends 99 01 message action (message 6/7 = multipoint on/off will disconnect a device, 8 = EQ/upscaling battery use);
 * the host answers 98 01 message action with action 1 = positive. Measured for multipoint (goal 8). */
sony_status sony_v1_parse_alert_ntfy(const uint8_t *p, size_t len, uint8_t *message, uint8_t *action_type);
size_t sony_v1_build_alert_reply(uint8_t message, uint8_t positive, uint8_t out[4]);

/* Read requests (all ids are *_GET_*): id, inquired type. */
size_t sony_v1_build_get(uint8_t command_id, uint8_t inquired_type, uint8_t out[2]);

#endif
