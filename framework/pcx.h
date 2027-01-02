#pragma once

// https://web.archive.org/web/20140314192326/http://bespin.org/~qz/pc-gpe/pcx.txt
// http://www.fysnet.net/pcxfile.htm

enum class PcxManufacturer : uint8_t
{
    ZSoft = 10
};

enum class PcPaintbrush : uint8_t
{
    Version2_5 = 0,
    Version2_8 = 2,
    Version2_8_1 = 3,
    ForWindows = 4,
    Version3_0 = 5
};

enum class PcxEncoding : uint8_t
{
    None, Rle
};

enum class PcxPalette : uint16_t
{
    None, Color, Grayscale
};

struct PcxHeader
{
    PcxManufacturer manufacturer;
    PcPaintbrush version;
    PcxEncoding encoding;
    uint8_t bitsPerPixel;
    uint16_t xMin;
    uint16_t yMin;
    uint16_t xMax;
    uint16_t yMax;
    uint16_t hDpi;
    uint16_t vDpi;
    uint8_t colorMap[16 * 3];
    uint8_t reserved;
    uint8_t nPlanes;
    uint16_t bytesPerLine;
    PcxPalette paletteInfo;
    uint16_t hScreenSize;
    uint16_t vScreenSize;
    uint8_t filler[54];
};

constexpr std::size_t PcxHeaderSize = 128;

static_assert(sizeof(PcxHeader) == PcxHeaderSize,
    "PCX header structure size mismatch");
