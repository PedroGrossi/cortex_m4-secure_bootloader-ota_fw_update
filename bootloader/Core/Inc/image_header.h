/**
 * @file    image_header.h
 * @brief   This file Layout of the image header at the start of every slot. 
 */
#ifndef IMAGE_HEADER_H
#define IMAGE_HEADER_H

#include <stdint.h>

/* ---- HEADER ------------------------------------------------------------------ */
#define IMAGE_HEADER_SIZE     0x200U
#define IMAGE_MAGIC           0x3141544FU   /* "OTA1" in a little-endian hex dump */
#define IMAGE_HEADER_VERSION  1U

/* ---- HEADER STRUCT ----------------------------------------------------------- */
typedef struct {
	uint32_t image_magic;          /* Fixed constant to identify the header */
	uint32_t image_header_version; /* Format version of this struct (must equal IMAGE_HEADER_VERSION) */
	uint32_t image_version;        /* bits 23..16 = major, 15..8 = minor, 7..0 = patch */
	uint32_t load_address;         /* Address the image's vector table was linked for (slot start + IMAGE_HEADER_SIZE, e.g. 0x08040200) */
	uint32_t image_size;           /* Size in bytes of the image after the header (see D-011) */
	uint32_t image_crc32;          /* CRC-32 over image_size bytes starting at slot_start + IMAGE_HEADER_SIZE (header excluded) */
} image_header_t;

_Static_assert(sizeof(image_header_t) == 24, "image_header_t layout changed: update tools/ packer to match");
_Static_assert(sizeof(image_header_t) <= IMAGE_HEADER_SIZE, "image_header_t should not be bigger than expected header size");

#endif /* IMAGE_HEADER_H */
