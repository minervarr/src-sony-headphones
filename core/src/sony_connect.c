#include "sony/sony_connect.h"

size_t sony_msg_get_capability_info(uint8_t out[2]) { out[0] = 0x02; out[1] = 0x00; return 2; }
size_t sony_msg_get_device_info(uint8_t t, uint8_t out[2]) { out[0] = 0x04; out[1] = t; return 2; }
size_t sony_msg_get_support_function(uint8_t out[2]) { out[0] = 0x06; out[1] = 0x00; return 2; }

sony_status sony_msg_parse_capability_info(const uint8_t *p, size_t len, sony_capability_info *out)
{
    size_t n;
    if (!p || !out || len <= 4 || p[0] != 0x03 || p[1] != 0x00) return SONY_ERR_ARG;
    n = p[3];
    if (len - 4 != n) return SONY_ERR_LENGTH;
    out->number = p[2];
    out->text = p + 4;
    out->text_len = n > 128 ? 128 : n;
    return SONY_OK;
}

sony_status sony_msg_parse_device_info(const uint8_t *p, size_t len, sony_device_info *out)
{
    if (!p || !out || len < 2 || p[0] != 0x05) return SONY_ERR_ARG;
    out->info_type = p[1];
    out->text = 0; out->text_len = 0; out->series = 0; out->color = 0;
    switch (p[1]) {
    case 1: case 2: {
        size_t n;
        if (len <= 3) return SONY_ERR_ARG;
        n = p[2];
        if (len - 3 != n || n > 128) return SONY_ERR_LENGTH;   /* rp.i / rp.g and StringData max 128 */
        out->text = p + 3; out->text_len = n;
        return SONY_OK;
    }
    case 3:
        if (len != 4) return SONY_ERR_LENGTH;
        out->series = p[2]; out->color = p[3];
        return SONY_OK;
    case 4:
        return SONY_OK;
    default:
        return SONY_ERR_ARG;
    }
}

sony_status sony_msg_parse_support_function(const uint8_t *p, size_t len, sony_support_list *out)
{
    size_t n;
    if (!p || !out || len <= 2 || p[0] != 0x07 || p[1] != 0x00) return SONY_ERR_ARG;
    n = p[2];
    if (len != n * 2 + 3) return SONY_ERR_LENGTH;
    out->count = (uint8_t)n;
    for (size_t i = 0; i < n; i++) {
        out->entries[i].function = p[3 + 2 * i];
        out->entries[i].value = p[4 + 2 * i];
    }
    return SONY_OK;
}

const char *sony_function_name(uint8_t table, uint8_t id)
{
    for (unsigned i = 0; i < sony_function_table_len; i++)
        if (sony_function_table[i].table == table && sony_function_table[i].id == id) return sony_function_table[i].name;
    return 0;
}

int sony_support_has(const sony_support_list *l, uint8_t function)
{
    for (unsigned i = 0; i < l->count; i++) if (l->entries[i].function == function) return 1;
    return 0;
}
