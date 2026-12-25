#include "sony/sony_messages.h"
#include "sony/sony_commandIds.h"

size_t sony_msg_get_protocol_info(uint8_t out[2])
{
    out[0] = (uint8_t)SONY_V2T1_CONNECT_GET_PROTOCOL_INFO;
    out[1] = 0; /* ConnectInquiredType.FIXED_VALUE */
    return 2;
}

sony_status sony_msg_parse_protocol_info(const uint8_t *p, size_t len, sony_protocol_info *out)
{
    if (!p || !out) return SONY_ERR_ARG;
    if (len != 8 || p[0] != SONY_V2T1_CONNECT_RET_PROTOCOL_INFO || p[1] != 0 || p[6] > 1 || p[7] > 1)
        return SONY_ERR_ARG;
    out->protocol_version = ((uint32_t)p[2] << 24) | ((uint32_t)p[3] << 16) | ((uint32_t)p[4] << 8) | p[5];
    out->flag_a = p[6];
    out->flag_b = p[7];
    return SONY_OK;
}

size_t sony_msg_ncasm_set_nc_on_off(uint8_t status, uint8_t onoff, uint8_t onoff2, uint8_t out[5])
{
    out[0] = (uint8_t)SONY_V2T1_NCASM_SET_PARAM;
    out[1] = 0x01; /* NcAsmInquiredType.NC_ON_OFF */
    out[2] = status;
    out[3] = onoff;
    out[4] = onoff2;
    return 5;
}
