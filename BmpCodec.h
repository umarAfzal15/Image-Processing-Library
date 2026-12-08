#ifndef BMP_CODEC_H
#define BMP_CODEC_H

#include <fstream>
#include <cstdint>
#include <string>
#include "Canvas.h"

// Little-Endian Write Helpers
inline void write16LE(std::ofstream& out, uint16_t value) {
    out.put(static_cast<char>(value));
    out.put(static_cast<char>(value >> 8));
}

inline void write32LE(std::ofstream& out, uint32_t value) {
    out.put(static_cast<char>(value));
    out.put(static_cast<char>(value >> 8));
    out.put(static_cast<char>(value >> 16));
    out.put(static_cast<char>(value >> 24));
}

// Little-Endian Read Helpers
inline uint16_t read16LE(std::ifstream& in) {
    uint8_t b0 = static_cast<uint8_t>(in.get());
    uint8_t b1 = static_cast<uint8_t>(in.get());
    return static_cast<uint16_t>(b0 | (b1 << 8));
}

inline uint32_t read32LE(std::ifstream& in) {
    uint8_t b0 = static_cast<uint8_t>(in.get());
    uint8_t b1 = static_cast<uint8_t>(in.get());
    uint8_t b2 = static_cast<uint8_t>(in.get());
    uint8_t b3 = static_cast<uint8_t>(in.get());
    return static_cast<uint32_t>(b0 | (b1 << 8) | (b2 << 16) | (b3 << 24));
}

// Handwritten 24-bit BMP Writer
inline bool writeBMP(const std::string& filePath, const Canvas& canvas) {
    int w = canvas.getWidth();
    int h = canvas.getHeight();
    if (w <= 0 || h <= 0 || canvas.getRawData() == nullptr) {
        return false;
    }

    int dataBytesPerRow = w * 3;
    int padding = (4 - (dataBytesPerRow % 4)) % 4;
    uint32_t rowBytes = dataBytesPerRow + padding;
    uint32_t imageSize = rowBytes * h;
    uint32_t fileSize = 54 + imageSize;

    std::ofstream out(filePath, std::ios::binary);
    if (!out.is_open()) {
        return false;
    }

    // 14-byte File Header
    out.put('B');
    out.put('M');
    write32LE(out, fileSize);
    write16LE(out, 0);
    write16LE(out, 0);
    write32LE(out, 54);

    // 40-byte DIB Info Header
    write32LE(out, 40);
    write32LE(out, static_cast<uint32_t>(w));
    write32LE(out, static_cast<uint32_t>(h));
    write16LE(out, 1);
    write16LE(out, 24);
    write32LE(out, 0);
    write32LE(out, imageSize);
    write32LE(out, 2835);
    write32LE(out, 2835);
    write32LE(out, 0);
    write32LE(out, 0);

    // Scanlines: Bottom-Up and BGR order
    for (int y = h - 1; y >= 0; --y) {
        for (int x = 0; x < w; ++x) {
            const Pixel& p = canvas.at(x, y);
            out.put(static_cast<char>(p.b));
            out.put(static_cast<char>(p.g));
            out.put(static_cast<char>(p.r));
        }
        for (int p = 0; p < padding; ++p) {
            out.put(0);
        }
    }

    return true;
}

// Handwritten 24-bit BMP Reader
inline bool readBMP(const std::string& path, Canvas& canvas) {
    std::ifstream in(path, std::ios::binary);
    if (!in.is_open()) {
        return false;
    }

    char magic[2];
    in.read(magic, 2);
    if (magic[0] != 'B' || magic[1] != 'M') {
        return false;
    }

    read32LE(in);
    read16LE(in);
    read16LE(in);
    uint32_t dataOffset = read32LE(in);

    uint32_t dibSize = read32LE(in);
    if (dibSize < 40) {
        return false;
    }

    int32_t width = static_cast<int32_t>(read32LE(in));
    int32_t height = static_cast<int32_t>(read32LE(in));
    uint16_t planes = read16LE(in);
    uint16_t bitsPerPixel = read16LE(in);
    uint32_t compression = read32LE(in);

    if (planes != 1 || bitsPerPixel != 24 || compression != 0 || width <= 0 || height <= 0) {
        return false;
    }

    Canvas temp(width, height);
    canvas.copyFrom(temp);
    in.seekg(dataOffset, std::ios::beg);

    int padding = (4 - ((width * 3) % 4)) % 4;

    for (int y = height - 1; y >= 0; --y) {
        for (int x = 0; x < width; ++x) {
            uint8_t b = static_cast<uint8_t>(in.get());
            uint8_t g = static_cast<uint8_t>(in.get());
            uint8_t r = static_cast<uint8_t>(in.get());

            Pixel& p = canvas.at(x, y);
            p.r = r;
            p.g = g;
            p.b = b;
        }
        for (int p = 0; p < padding; ++p) {
            in.get();
        }
    }

    return true;
}

#endif