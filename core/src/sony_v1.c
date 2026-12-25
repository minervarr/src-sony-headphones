#include <string.h>
#include "sony/sony_v1.h"

#define NEED(c) do { if (!(c)) return SONY_ERR_ARG; } while (0)

static sony_status copy_str(const uint8_t *s, size_t n, char *str, size_t cap)
{
    if (cap == 0 || n + 1 > cap) return SONY_ERR_ARG;
    memcpy(str, s, n); str[n] = 0;
    return SONY_OK;
}

sony_status sony_v1_parse_protocol_info(const uint8_t *p, size_t len, uint16_t *version)
{
    NEED(p && version && len == 4 && p[0] == 0x01 && p[1] <= 0);
    *version = (uint16_t)((p[2] << 8) | p[3]);
    return SONY_OK;
}

sony_status sony_v1_parse_capability_info(const uint8_t *p, size_t len, uint8_t *n_out, char *str, size_t cap)
{
    NEED(p && len >= 4 && p[0] == 0x03 && p[1] == 0 && (size_t)p[3] + 4 == len);
    *n_out = p[2];
    return copy_str(p + 4, p[3], str, cap);
}

sony_status sony_v1_parse_device_info_string(const uint8_t *p, size_t len, uint8_t *kind_out, char *str, size_t cap)
{
    NEED(p && len >= 3 && p[0] == 0x05 && (p[1] == 1 || p[1] == 2) && (size_t)p[2] + 3 == len);
    *kind_out = p[1];
    return copy_str(p + 3, p[2], str, cap);
}

sony_status sony_v1_parse_device_info_series(const uint8_t *p, size_t len, uint8_t *series, uint8_t *color)
{
    NEED(p && len == 4 && p[0] == 0x05 && p[1] == 3);
    *series = p[2]; *color = p[3];
    return SONY_OK;
}

sony_status sony_v1_parse_support_function(const uint8_t *p, size_t len, uint8_t *ids, size_t cap, size_t *n_out)
{
    NEED(p && len >= 3 && p[0] == 0x07 && p[1] == 0 && (size_t)p[2] + 3 == len && p[2] <= cap);
    memcpy(ids, p + 3, p[2]); *n_out = p[2];
    return SONY_OK;
}

int sony_v1_function_supported(const uint8_t *ids, size_t n, uint8_t f)
{
    for (size_t i = 0; i < n; i++) if (ids[i] == f) return 1;
    return 0;
}

sony_status sony_v1_parse_battery(const uint8_t *p, size_t len, uint8_t *level, uint8_t *charging)
{
    NEED(p && len == 4 && p[0] == 0x11 && p[1] == 0 && (p[3] <= 1 || p[3] == 0xF0));
    *level = p[2]; *charging = p[3];
    return SONY_OK;
}

sony_status sony_v1_parse_audio_codec(const uint8_t *p, size_t len, uint8_t *codec)
{
    NEED(p && len == 3 && p[0] == 0x19 && p[1] == 0);
    *codec = p[2];
    return SONY_OK;
}

sony_status sony_v1_parse_upscaling_effect(const uint8_t *p, size_t len, uint8_t *effect_type, uint8_t *status)
{
    NEED(p && len == 4 && p[0] == 0x15 && p[1] == 0);
    *effect_type = p[2]; *status = p[3];
    return SONY_OK;
}

sony_status sony_v1_parse_ncasm_status(const uint8_t *p, size_t len, uint8_t *type, uint8_t *status)
{
    NEED(p && len == 3 && p[0] == 0x63);
    *type = p[1]; *status = p[2];
    return SONY_OK;
}

sony_status sony_v1_parse_ncasm_param(const uint8_t *p, size_t len, sony_v1_ncasm *o)
{
    NEED(p && o && len == 8 && p[0] == 0x67 && p[1] == 0x02);
    o->effect = p[2]; o->nc_setting_type = p[3]; o->nc_value = p[4];
    o->asm_setting_type = p[5]; o->asm_id = p[6]; o->asm_level = p[7];
    return SONY_OK;
}

size_t sony_v1_build_ncasm_set(const sony_v1_ncasm *v, uint8_t out[8])
{
    out[0] = 0x68; out[1] = 0x02; out[2] = v->effect; out[3] = v->nc_setting_type; out[4] = v->nc_value;
    out[5] = v->asm_setting_type; out[6] = v->asm_id; out[7] = v->asm_level;
    return 8;
}

sony_status sony_v1_parse_eq_param(const uint8_t *p, size_t len, sony_v1_eq *o)
{
    NEED(p && o && len >= 4 && p[0] == 0x57 && (p[1] == 1 || p[1] == 3) && p[3] <= sizeof o->bands && (size_t)p[3] + 4 == len);
    o->type = p[1]; o->preset = p[2]; o->nbands = p[3];
    memcpy(o->bands, p + 4, p[3]);
    return SONY_OK;
}

size_t sony_v1_build_get(uint8_t id, uint8_t type, uint8_t out[2]) { out[0] = id; out[1] = type; return 2; }

sony_status sony_v1_parse_connection_mode(const uint8_t *p, size_t len, uint8_t *t, uint8_t *v)
{ NEED(p && len == 4 && p[0] == 0xE7 && p[1] == 1 && p[3] <= 1); *t = p[2]; *v = p[3]; return SONY_OK; }

sony_status sony_v1_parse_smart_talking(const uint8_t *p, size_t len, uint8_t *t, uint8_t *v)
{ NEED(p && len == 4 && p[0] == 0xF7 && p[1] == 5 && p[3] <= 1); *t = p[2]; *v = p[3]; return SONY_OK; }

sony_status sony_v1_parse_assignable(const uint8_t *p, size_t len, uint8_t *presets, size_t cap, size_t *n_out)
{
    NEED(p && len >= 3 && p[0] == 0xF7 && p[1] == 6 && (size_t)p[2] + 3 == len && p[2] <= cap);
    memcpy(presets, p + 3, p[2]); *n_out = p[2];
    return SONY_OK;
}

sony_status sony_v1_parse_general_setting_bool(const uint8_t *p, size_t len, uint8_t *setting, uint8_t *kind, uint8_t *value)
{
    NEED(p && len == 4 && p[0] == 0xD7 && p[1] >= 0xD1 && p[1] <= 0xD3 && p[2] == 1 && p[3] <= 1);
    *setting = p[1]; *kind = p[2]; *value = p[3];
    return SONY_OK;
}

sony_status sony_v1_parse_play_status(const uint8_t *p, size_t len, uint8_t *cs, uint8_t *pb)
{ NEED(p && len == 4 && p[0] == 0xA3 && p[1] == 1); *cs = p[2]; *pb = p[3]; return SONY_OK; }

sony_status sony_v1_parse_optimizer_param(const uint8_t *p, size_t len, uint8_t out[4])
{ NEED(p && len == 6 && p[0] == 0x87 && p[1] == 1); memcpy(out, p + 2, 4); return SONY_OK; }

sony_status sony_v1_parse_voice_guidance_status(const uint8_t *p, size_t len, uint8_t *t, uint8_t *v)
{ NEED(p && len == 4 && p[0] == 0x43 && p[1] == 1); *t = p[2]; *v = p[3]; return SONY_OK; }

sony_status sony_v1_parse_voice_guidance_param(const uint8_t *p, size_t len, uint8_t *t, uint8_t *v)
{ NEED(p && len == 4 && p[0] == 0x47 && p[1] == 1); *t = p[2]; *v = p[3]; return SONY_OK; }

size_t sony_v1_build_ambient_on(uint8_t asm_id, uint8_t level, uint8_t out[8])
{
    if (level < 2 || level > 20 || asm_id > 1) return 0;
    out[0] = 0x68; out[1] = 0x02; out[2] = 0x11; out[3] = 0x01; out[4] = 0x00; out[5] = 0x01; out[6] = asm_id; out[7] = level;
    return 8;
}

size_t sony_v1_build_nc_dual(uint8_t asm_id, uint8_t out[8])
{
    if (asm_id > 1) return 0;
    out[0] = 0x68; out[1] = 0x02; out[2] = 0x01; out[3] = 0x02; out[4] = 0x02; out[5] = 0x01; out[6] = asm_id; out[7] = 0x00;
    return 8;
}

size_t sony_v1_build_eq_preset(uint8_t preset, uint8_t out[4])
{
    out[0] = 0x58; out[1] = 0x01; out[2] = preset; out[3] = 0x00;
    return 4;
}

size_t sony_v1_build_nc_off(uint8_t asm_id, uint8_t out[8])
{
    if (asm_id > 1) return 0;
    out[0] = 0x68; out[1] = 0x02; out[2] = 0x00; out[3] = 0x02; out[4] = 0x00; out[5] = 0x01; out[6] = asm_id; out[7] = 0x00;
    return 8;
}

#define B4(a, b, c2, d, o) ((o)[0] = (a), (o)[1] = (b), (o)[2] = (c2), (o)[3] = (d), (size_t)4)
size_t sony_v1_build_smart_talking(uint8_t on, uint8_t out[4]) { return on > 1 ? 0 : B4(0xF8, 0x05, 0x01, on, out); }
size_t sony_v1_build_connection_mode(uint8_t v, uint8_t out[4]) { return v > 1 ? 0 : B4(0xE8, 0x01, 0x00, v, out); }
size_t sony_v1_build_touch_panel(uint8_t on, uint8_t out[4]) { return on > 1 ? 0 : B4(0xD8, 0xD1, 0x01, on, out); }
size_t sony_v1_build_assignable(uint8_t preset, uint8_t out[4]) { return B4(0xF8, 0x06, 0x01, preset, out); }
size_t sony_v1_build_voice_guidance(uint8_t on, uint8_t out[4]) { return on > 1 ? 0 : B4(0x48, 0x01, 0x01, on, out); }

size_t sony_v1_build_multipoint(uint8_t on, uint8_t out[4]) { return on > 1 ? 0 : B4(0xD8, 0xD2, 0x01, on, out); }
size_t sony_v1_build_alert_status(uint8_t out[3]) { out[0] = 0x94; out[1] = 0x01; out[2] = 0x00; return 3; }
size_t sony_v1_build_dsee(uint8_t automatic, uint8_t out[4]) { return automatic > 1 ? 0 : B4(0xE8, 0x02, 0x00, automatic, out); }

sony_status sony_v1_parse_dsee(const uint8_t *p, size_t len, uint8_t *value)
{ NEED(p && len == 4 && p[0] == 0xE7 && p[1] == 2 && p[2] == 0 && p[3] <= 1); *value = p[3]; return SONY_OK; }

size_t sony_v1_build_eq_bands(uint8_t preset, const uint8_t *bands, uint8_t n, uint8_t out[20])
{
    if (n > 16) return 0;
    out[0] = 0x58; out[1] = 0x01; out[2] = preset; out[3] = n;
    if (n) memcpy(out + 4, bands, n);
    return (size_t)4 + n;
}

sony_status sony_v1_parse_smart_options(const uint8_t *p, size_t len, sony_v1_smart_options *o)
{
    NEED(p && o && len == 6 && p[0] == 0xFB && p[1] == 5 && p[3] <= 2 && p[4] <= 1 && p[5] <= 3);
    o->detail = p[2]; o->sensitivity = p[3]; o->voice = p[4]; o->mode_out_time = p[5];
    return SONY_OK;
}

size_t sony_v1_build_smart_options(const sony_v1_smart_options *v, uint8_t out[6])
{
    if (v->sensitivity > 2 || v->voice > 1 || v->mode_out_time > 3) return 0;
    out[0] = 0xFC; out[1] = 0x05; out[2] = v->detail; out[3] = v->sensitivity; out[4] = v->voice; out[5] = v->mode_out_time;
    return 6;
}

sony_status sony_v1_parse_cap_optimizer(const uint8_t *p, size_t len, sony_v1_cap_optimizer *o)
{
    NEED(p && o && len == 7 && p[0] == 0x81);
    o->type = p[1]; o->personal_type = p[3]; o->personal_v = p[4]; o->baro_type = p[5]; o->baro_v = p[6];
    return SONY_OK;
}

sony_status sony_v1_parse_cap_play(const uint8_t *p, size_t len, sony_v1_cap_play *o)
{
    NEED(p && o && len == 5 && p[0] == 0xA1 && p[1] == 1);
    o->supported_mask = p[2]; o->control_type = p[3]; o->metadata_type = p[4];
    return SONY_OK;
}

sony_status sony_v1_parse_cap_eq(const uint8_t *p, size_t len, sony_v1_cap_eq *o)
{
    NEED(p && o && len >= 5 && p[0] == 0x51 && p[4] <= sizeof o->presets);
    o->bands = p[2]; o->steps = p[3]; o->npresets = p[4];
    size_t i = 5;
    for (uint8_t k = 0; k < o->npresets; k++) {
        NEED(i + 2 <= len);
        o->presets[k] = p[i];
        i += 2 + (size_t)p[i + 1];
    }
    NEED(i == len);
    return SONY_OK;
}

sony_status sony_v1_parse_cap_ncasm(const uint8_t *p, size_t len, sony_v1_cap_ncasm *o)
{
    NEED(p && o && len >= 6 && p[0] == 0x61 && p[1] == 2 && p[5] <= 4 && len == (size_t)6 + 2 * p[5]);
    o->setting_type = p[2]; o->asm_setting_type = p[4]; o->nids = p[5];
    memset(o->ids, 0, sizeof o->ids); memset(o->steps, 0, sizeof o->steps);
    for (size_t k = 0; k < 4 && k < o->nids; k++) { o->ids[k] = p[6 + 2 * k]; o->steps[k] = p[7 + 2 * k]; }
    return SONY_OK;
}

sony_status sony_v1_parse_cap_smart_talking(const uint8_t *p, size_t len, uint8_t *st, uint8_t *pv, uint8_t *dt)
{
    NEED(p && len >= 5 && p[0] == 0xF1 && p[1] == 5);
    *st = p[2]; *pv = p[3]; *dt = p[4];
    return SONY_OK;
}

sony_status sony_v1_parse_cap_connection_mode(const uint8_t *p, size_t len, uint8_t *st)
{ NEED(p && len == 3 && p[0] == 0xE1 && p[1] == 1); *st = p[2]; return SONY_OK; }

sony_status sony_v1_parse_cap_upscaling(const uint8_t *p, size_t len, uint8_t *ut, uint8_t *st)
{ NEED(p && len == 4 && p[0] == 0xE1 && p[1] == 2); *ut = p[2]; *st = p[3]; return SONY_OK; }

sony_status sony_v1_parse_cap_general_setting(const uint8_t *p, size_t len, uint8_t *setting, char *title, size_t cap)
{
    NEED(p && len >= 4 && p[0] == 0xD1 && p[1] >= 0xD1 && p[1] <= 0xD3 && p[2] == 2 && (size_t)p[3] + 4 <= len);
    *setting = p[1];
    return copy_str(p + 4, p[3], title, cap);
}

sony_status sony_v1_parse_cap_voice_guidance(const uint8_t *p, size_t len, uint8_t *ids, size_t cap, size_t *n_out)
{
    NEED(p && len >= 5 && p[0] == 0x41 && p[1] == 1 && (size_t)p[4] + 5 == len && p[4] <= cap);
    memcpy(ids, p + 5, p[4]); *n_out = p[4];
    return SONY_OK;
}

sony_status sony_v1_parse_peripheral_capability(const uint8_t *p, size_t len, uint8_t *type, uint8_t *vals, size_t cap, size_t *n_out)
{
    NEED(p && len > 1 && p[0] == 0x31 && len - 2 <= cap);
    *type = p[1]; memcpy(vals, p + 2, len - 2); *n_out = len - 2;
    return SONY_OK;
}

sony_status sony_v1_parse_peripheral_status(const uint8_t *p, size_t len, uint8_t *type, uint8_t *a, uint8_t *b)
{
    NEED(p && len == 4 && p[0] == 0x33);
    *type = p[1]; *a = p[2]; *b = p[3];
    return SONY_OK;
}

sony_status sony_v1_parse_cap_assignable(const uint8_t *p, size_t len, sony_v1_cap_assignable *o)
{
    NEED(p && o && len >= 3 && p[0] == 0xF1 && p[1] == 6 && p[2] <= 2);
    memset(o, 0, sizeof *o);
    o->nkeys = p[2];
    size_t i = 3;
    for (uint8_t k = 0; k < o->nkeys; k++) {
        sony_v1_cap_key *key = &o->keys[k];
        NEED(i + 4 <= len);
        key->key = p[i]; key->key_type = p[i + 1]; key->default_preset = p[i + 2]; key->npresets = p[i + 3];
        NEED(key->npresets <= 8);
        i += 4;
        for (uint8_t q = 0; q < key->npresets; q++) {
            sony_v1_cap_preset *pr = &key->presets[q];
            NEED(i + 2 <= len);
            pr->preset = p[i]; pr->nactions = p[i + 1];
            NEED(pr->nactions <= 8);
            i += 2;
            for (uint8_t a = 0; a < pr->nactions; a++) {
                NEED(i + 2 <= len);
                pr->action[a] = p[i]; pr->function[a] = p[i + 1];
                i += 2;
            }
        }
    }
    NEED(i == len);
    return SONY_OK;
}

sony_status sony_v1_parse_power_saving(const uint8_t *p, size_t len, uint8_t *st, uint8_t *v)
{ NEED(p && len == 4 && p[0] == 0xF7 && p[1] == 2 && p[3] <= 1); *st = p[2]; *v = p[3]; return SONY_OK; }

size_t sony_v1_build_power_saving(uint8_t on, uint8_t out[4])
{ if (on > 1) return 0; out[0] = 0xF8; out[1] = 0x02; out[2] = 0x00; out[3] = on; return 4; }

size_t sony_v1_build_optimizer_control(uint8_t start, uint8_t out[4])
{ if (start > 1) return 0; out[0] = 0x84; out[1] = 0x01; out[2] = 0x00; out[3] = start; return 4; }

sony_status sony_v1_parse_optimizer_status(const uint8_t *p, size_t len, uint8_t *st, uint8_t *pr)
{ NEED(p && len == 4 && p[0] == 0x83 && p[1] == 1); *st = p[2]; *pr = p[3]; return SONY_OK; }

size_t sony_v1_build_wearing_control(uint8_t on, uint8_t out[4])
{ if (on > 1) return 0; out[0] = 0xF8; out[1] = 0x03; out[2] = 0x00; out[3] = on; return 4; }

size_t sony_v1_build_auto_power_off(uint8_t active, uint8_t out[5])
{ if (active != 0x10 && active != 0x11) return 0; out[0] = 0xF8; out[1] = 0x04; out[2] = 0x01; out[3] = active; out[4] = 0x00; return 5; }

sony_status sony_v1_parse_wearing_control(const uint8_t *p, size_t len, uint8_t *on)
{ NEED(p && len == 4 && p[0] == 0xF7 && p[1] == 3 && p[2] == 0 && p[3] <= 1); *on = p[3]; return SONY_OK; }

sony_status sony_v1_parse_auto_power_off(const uint8_t *p, size_t len, uint8_t *active, uint8_t *time_id)
{ NEED(p && len == 5 && p[0] == 0xF7 && p[1] == 4 && p[2] == 1); *active = p[3]; *time_id = p[4]; return SONY_OK; }

sony_status sony_v1_parse_cap_wearing(const uint8_t *p, size_t len, uint8_t *st)
{ NEED(p && len == 3 && p[0] == 0xF1 && p[1] == 3); *st = p[2]; return SONY_OK; }

sony_status sony_v1_parse_cap_auto_power_off(const uint8_t *p, size_t len, uint8_t *ids, size_t cap, size_t *n_out)
{ NEED(p && len >= 3 && p[0] == 0xF1 && p[1] == 4 && (size_t)p[2] + 3 == len && p[2] <= cap); memcpy(ids, p + 3, p[2]); *n_out = p[2]; return SONY_OK; }

sony_status sony_v1_parse_updt_string(const uint8_t *p, size_t len, uint8_t *type, char *out, size_t cap)
{ NEED(p && len >= 3 && p[0] == 0x37 && (size_t)p[2] + 3 == len); *type = p[1]; return copy_str(p + 3, p[2], out, cap); }

sony_status sony_v1_parse_updt_byte(const uint8_t *p, size_t len, uint8_t *type, uint8_t *value)
{ NEED(p && len == 3 && p[0] == 0x37); *type = p[1]; *value = p[2]; return SONY_OK; }

sony_status sony_v1_parse_bt_device_info(const uint8_t *p, size_t len, uint8_t *type, char *out, size_t cap)
{ NEED(p && len >= 3 && p[0] == 0x1D && (size_t)p[2] + 3 == len); *type = p[1]; return copy_str(p + 3, p[2], out, cap); }

sony_status sony_v1_parse_eq_ext(const uint8_t *p, size_t len, sony_v1_eq_ext *o)
{
    NEED(p && o && len >= 3 && p[0] == 0x5B && p[2] <= 16 && len == (size_t)3 + 3u * p[2]);
    o->type = p[1]; o->n = p[2];
    for (uint8_t k = 0; k < o->n; k++) { o->band_type[k] = p[3 + 3 * k]; o->value[k] = (uint16_t)((p[4 + 3 * k] << 8) | p[5 + 3 * k]); }
    return SONY_OK;
}

sony_status sony_v1_parse_play_text(const uint8_t *p, size_t len, uint8_t *dt, uint8_t *ns, char *out, size_t cap)
{ NEED(p && len >= 5 && p[0] == 0xA7 && p[1] == 1 && p[2] != 0x20 && (size_t)p[4] + 5 == len); *dt = p[2]; *ns = p[3]; return copy_str(p + 5, p[4], out, cap); }

sony_status sony_v1_parse_play_volume(const uint8_t *p, size_t len, uint8_t *vol)
{ NEED(p && len == 4 && p[0] == 0xA7 && p[1] == 1 && p[2] == 0x20); *vol = p[3]; return SONY_OK; }

sony_status sony_v1_parse_paired_devices(const uint8_t *p, size_t len, sony_v1_paired_device *out, size_t cap, size_t *n_out, uint8_t *playback)
{
    NEED(p && out && n_out && playback && len >= 3 && p[0] == 0x37 && p[1] == 0x01 && p[2] <= cap);
    size_t i = 3;
    for (uint8_t k = 0; k < p[2]; k++) {
        NEED(i + 19 <= len);
        memcpy(out[k].address, p + i, 17); out[k].address[17] = 0;
        out[k].status = p[i + 17];
        size_t nl = p[i + 18];
        NEED(nl >= 1 && nl <= 128 && i + 19 + nl <= len);
        memcpy(out[k].name, p + i + 19, nl); out[k].name[nl] = 0;
        i += 19 + nl;
    }
    NEED(i + 1 == len);
    *playback = p[i];
    *n_out = p[2];
    return SONY_OK;
}

sony_status sony_v1_parse_common_status(const uint8_t *p, size_t len, uint8_t *id, uint8_t *type, uint8_t *status)
{
    NEED(p && len == 3 && (p[0] == 0x53 || p[0] == 0xD3 || p[0] == 0xE3 || (p[0] == 0xF3 && p[1] <= 4)) && p[2] <= 1);
    *id = p[0]; *type = p[1]; *status = p[2];
    return SONY_OK;
}

sony_status sony_v1_parse_alert_ntfy(const uint8_t *p, size_t len, uint8_t *message, uint8_t *action_type)
{ NEED(p && len == 4 && p[0] == 0x99 && p[1] == 0x01 && p[3] <= 2); *message = p[2]; *action_type = p[3]; return SONY_OK; }

size_t sony_v1_build_alert_reply(uint8_t message, uint8_t positive, uint8_t out[4])
{ if (positive > 1) return 0; out[0] = 0x98; out[1] = 0x01; out[2] = message; out[3] = positive; return 4; }

size_t sony_v1_build_eq_custom(const int8_t db[6], uint8_t out[10])
{
    out[0] = 0x58; out[1] = 0x01; out[2] = 0xFF; out[3] = 0x06;
    for (int i = 0; i < 6; i++) { if (db[i] < -10 || db[i] > 10) return 0; out[4 + i] = (uint8_t)(db[i] + 10); }
    return 10;
}

sony_status sony_v1_parse_smart_talking_status(const uint8_t *p, size_t len, uint8_t *status, uint8_t *effect_active)
{ NEED(p && len == 4 && p[0] == 0xF3 && p[1] == 0x05 && p[2] <= 1 && p[3] <= 1); *status = p[2]; *effect_active = p[3]; return SONY_OK; }

sony_status sony_v1_parse_assignable_status(const uint8_t *p, size_t len, uint8_t *status, size_t cap, size_t *n_out)
{
    NEED(p && len >= 3 && p[0] == 0xF3 && p[1] == 0x06 && p[2] <= cap && len == (size_t)3 + p[2]);
    for (uint8_t k = 0; k < p[2]; k++) { NEED(p[3 + k] <= 1); status[k] = p[3 + k]; }
    *n_out = p[2];
    return SONY_OK;
}
