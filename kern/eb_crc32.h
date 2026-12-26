/* CRC32 (wie bei ZIP und PNG). Mehrbyte-Werte gehen immer Big Endian ein,
   damit alle Plattformen dieselbe Prüfsumme berechnen. */
#ifndef EB_CRC32_H
#define EB_CRC32_H

#include <stdint.h>

#define EB_CRC32_START ((uint32_t)0xFFFFFFFF)

uint32_t eb_crc32_bytes(uint32_t crc, const uint8_t *daten, uint32_t laenge);
uint32_t eb_crc32_u8(uint32_t crc, uint8_t wert);
uint32_t eb_crc32_u16(uint32_t crc, uint16_t wert);
uint32_t eb_crc32_u32(uint32_t crc, uint32_t wert);
uint32_t eb_crc32_i32(uint32_t crc, int32_t wert);
uint32_t eb_crc32_ende(uint32_t crc);

#endif
