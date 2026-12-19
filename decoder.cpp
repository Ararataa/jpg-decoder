#include "decoder.hpp"
#include "bitReader.hpp"
#include <fstream>
#include <vector>
#include <array>
#include <cmath>
#include <algorithm>
#include <stdexcept>
#include <iterator>

int JPEGdecoder::readByte() {
    if (pos >= file.size())
        throw std::runtime_error("Unexpected end of JPEG");

    return file[pos++];
}

int JPEGdecoder::readWord() {
    return (readByte() << 8) | readByte();
}

int JPEGdecoder::nextMarker() {
    while (pos < file.size() && file[pos] != 0xFF)
        ++pos;

    if (pos >= file.size())
        throw std::runtime_error("JPEG marker not found");

    while (pos < file.size() && file[pos] == 0xFF)
        ++pos;

    return readByte();
}

void JPEGdecoder::skipSegment() {
    int length = readWord();

    if (length < 2 || pos + length - 2 > file.size())
        throw std::runtime_error("Invalid JPEG segment");

    pos += length - 2;
}

void JPEGdecoder::readDQT() {
    int length = readWord();
    size_t end = pos + length - 2;

    while (pos < end) {
        int info = readByte();

        int precision = info >> 4;
        int tableId = info & 0x0F;

        if (tableId >= 4 || precision > 1)
            throw std::runtime_error("Unsupported quantization table");

        for (int i = 0; i < 64; ++i) {
            int value = precision ? readWord() : readByte();

            quantTables[tableId][zigzag[i]] = value;
        }

        quantValid[tableId] = true;
    }
}

void JPEGdecoder::readDHT()
{
    int length = readWord();
    size_t end = pos + length - 2;

    while (pos < end) {
        int info = readByte();

        int type = info >> 4;
        int id = info & 0x0F;

        if (type > 1 || id >= 4)
            throw std::runtime_error("Invalid Huffman table");

        HuffmanTable& table = huffmanTables[id][type];

        int total = 0;

        for (int i = 1; i <= 16; ++i) {
            table.count[i] = readByte();
            total += table.count[i];
        }

        if (total > 256)
            throw std::runtime_error("Invalid Huffman table size");

        table.symbols.resize(total);

        for (int i = 0; i < total; ++i)
            table.symbols[i] = readByte();
    }
}

void JPEGdecoder::readSOF0() {
	int length = readWord();

    int precision = readByte();

    if (precision != 8)
    throw std::runtime_error("Only 8-bit JPEG supported");

    height = readWord();
    width = readWord();

    int count = readByte();

    if (count != 1 && count != 3)
    	throw std::runtime_error("Only grayscale and three-component JPEG supported");

        components.resize(count);

    for (int i = 0; i < count; ++i) {
        Component& c = components[i];

        c.id = readByte();

        int sampling = readByte();

        c.h = sampling >> 4;
        c.v = sampling & 0x0F;

        c.quant = readByte();

        if (c.h < 1 || c.h > 4 || c.v < 1 || c.v > 4 || c.quant >= 4)
            throw std::runtime_error("Invalid component parameters");

        maxH = std::max(maxH, c.h);
        maxV = std::max(maxV, c.v);
    }

    int consumed = 6 + count * 3;

    if (length != consumed + 2)
    	throw std::runtime_error("Invalid SOF0 segment length");
}

int JPEGdecoder::decodeHuffman(BitReader& reader, const HuffmanTable& table) {
	int code = 0;
	int index = 0;
	int firstCode = 0;

	for (int length = 1; length <= 16; ++length) {
		code = (code << 1) | reader.getBit();

		int count = table.count[length];

		if (code < firstCode + count) {
			return table.symbols[index + code - firstCode];
		}

		index += count;
		firstCode = (firstCode + count) << 1;
	}

	throw std::runtime_error("Invalid Huffman code");
}

int JPEGdecoder::receiveExtend(BitReader& reader, int size) {
    if (size == 0)
        return 0;

    int value = reader.getBits(size);

    if (value < (1 << (size - 1)))
        value -= (1 << size) - 1;

    return value;
}

void JPEGdecoder::inverseDCT(const std::array<int, 64>& coefficients, int* output) {
    static const double pi = 3.14159265358979323846;

    for (int y = 0; y < 8; ++y) {
        for (int x = 0; x < 8; ++x) {
            double sum = 0.0;

            for (int v = 0; v < 8; ++v) {
                for (int u = 0; u < 8; ++u) {
                    double cu = (u == 0) ? 1.0 / std::sqrt(2.0) : 1.0;
                    double cv = (v == 0) ? 1.0 / std::sqrt(2.0) : 1.0;

                    double a = std::cos((2 * x + 1) * u * pi / 16.0);
                    double b = std::cos((2 * y + 1) * v * pi / 16.0);

                    sum += cu * cv * coefficients[v * 8 + u] * a * b;
                }
            }

            int value = static_cast<int>(
                std::round(sum / 4.0 + 128.0)
            );

            output[y * 8 + x] = std::clamp(value, 0, 255);
        }
    }
}

void JPEGdecoder::decodeBlock(BitReader& reader, Component& component, int* output) {
    std::array<int, 64> coefficients{0};

    const HuffmanTable& dcTable = huffmanTables[component.dc][0];

    const HuffmanTable& acTable = huffmanTables[component.ac][1];

    int dcSize = decodeHuffman(reader, dcTable);

    component.previousDC += receiveExtend(reader, dcSize);

    coefficients[0] = component.previousDC * quantTables[component.quant][0];

    int k = 1;

    while (k < 64) {
        int symbol = decodeHuffman(reader, acTable);

        int run = symbol >> 4;
        int size = symbol & 0x0F;

        if (size == 0) {
        	if (run == 0)
            	break;

            if (run != 15)
                throw std::runtime_error("Invalid AC coefficient run");

            k += 16;
            continue;
        }

        k += run;

        if (k >= 64)
            throw std::runtime_error("Invalid AC coefficient position");

        int value = receiveExtend(reader, size);

        coefficients[zigzag[k]] =value * quantTables[component.quant][zigzag[k]];

        ++k;
    }

    inverseDCT(coefficients, output);
}

void JPEGdecoder::readSOS() {
    int length = readWord();

    int count = readByte();

    if (count != static_cast<int>(components.size()))
        throw std::runtime_error("Only single interleaved scan supported");

    for (int i = 0; i < count; ++i) {
        int id = readByte();
        int tables = readByte();

        bool found = false;

        for (Component& c : components) {
            if (c.id == id) {
                c.dc = tables >> 4;
                c.ac = tables & 0x0F;

                if (c.dc >= 4 || c.ac >= 4)
                throw std::runtime_error("Invalid scan Huffman table");

                found = true;
                break;
            }
        }

        if (!found)
            throw std::runtime_error("Unknown JPEG component");
    }

    int spectralStart = readByte();
    int spectralEnd = readByte();
    int approximation = readByte();

    if (spectralStart != 0 || spectralEnd != 63 || approximation != 0) {
        throw std::runtime_error("Only baseline sequential JPEG supported");
    }

    if (length != 6 + count * 2)
        throw std::runtime_error("Invalid SOS segment length");
}

void JPEGdecoder::decodeScan() {
    int mcuWidth = maxH * 8;
    int mcuHeight = maxV * 8;

    int mcuColumns = (width + mcuWidth - 1) / mcuWidth;
    int mcuRows = (height + mcuHeight - 1) / mcuHeight;

    for (Component& c : components) {
        c.width = mcuColumns * c.h * 8;
        c.height = mcuRows * c.v * 8;

        c.data.resize(c.width * c.height);
    }

    BitReader reader(file, pos);

    for (int my = 0; my < mcuRows; ++my) {
        for (int mx = 0; mx < mcuColumns; ++mx) {
            for (Component& c : components) {
                for (int by = 0; by < c.v; ++by) {
                    for (int bx = 0; bx < c.h; ++bx) {
                        int block[64];

                        decodeBlock(reader, c, block);

                        int startX = mx * c.h * 8 + bx * 8;
                        int startY = my * c.v * 8 + by * 8;

                        for (int y = 0; y < 8; ++y) {
                            for (int x = 0; x < 8; ++x) {
								int index = (startY + y) * c.width + startX + x;
                                c.data[index] = block[y * 8 + x];
                            }
                        }
                    }
                }
            }
        }
    }
}

int JPEGdecoder::getComponentPixel(const Component& c, int x, int y) {
    int sx = x * c.h / maxH;
    int sy = y * c.v / maxV;

    sx = std::min(sx, c.width - 1);
    sy = std::min(sy, c.height - 1);

    return c.data[sy * c.width + sx];
}

std::vector<std::vector<int> > JPEGdecoder::decode(const std::string& filename) {
    std::ifstream input(filename, std::ios::binary);

    if (!input)
        throw std::runtime_error("Cannot open JPEG file");

    file.assign(
        std::istreambuf_iterator<char>(input),
        std::istreambuf_iterator<char>()
    );

    pos = 0;

    if (readWord() != 0xFFD8)
        throw std::runtime_error("Not a JPEG file");

    bool frameFound = false;
    bool scanFound = false;

    while (pos < file.size()) {
        int marker = nextMarker();

        switch (marker) {
            case 0xDB:
                readDQT();
                break;

            case 0xC4:
                readDHT();
                break;

            case 0xC0:
                if (frameFound)
                    throw std::runtime_error("Multiple frame headers");

                readSOF0();
                frameFound = true;
                break;

            case 0xDA:
                if (!frameFound)
                    throw std::runtime_error("Missing JPEG frame header");

                readSOS();

                for (const Component& c : components) {
                    if (!quantValid[c.quant])
                        throw std::runtime_error("Missing quantization table");
                }

                decodeScan();
                scanFound = true;
                break;

            case 0xD9:
                if (!scanFound)
                    throw std::runtime_error("Missing JPEG scan");

                return createRGB();

            case 0xD8:
                throw std::runtime_error("Unexpected SOI marker");

            case 0x01:
                break;

            default:
                if (marker >= 0xD0 && marker <= 0xD7)
                    throw std::runtime_error("Unexpected restart marker");

                if (marker >= 0xC0 && marker <= 0xCF &&
                    marker != 0xC4 && marker != 0xC8 &&
                    marker != 0xCC) {
                    throw std::runtime_error("Unsupported JPEG coding mode");
                }

                skipSegment();
                break;
        }
    }

    if (!scanFound)
        throw std::runtime_error("JPEG scan not found");

    return createRGB();
}
std::vector<std::vector<int> > JPEGdecoder::createRGB() {
	std::vector<std::vector<int> > image(height, std::vector<int>(width));

    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            int r, g, b;

            if (components.size() == 1) {
                r = g = b = getComponentPixel(components[0], x, y);
            } else {
                double Y = getComponentPixel(components[0], x, y);
                double Cb = getComponentPixel(components[1], x, y) - 128.0;
                double Cr = getComponentPixel(components[2], x, y) - 128.0;

                r = static_cast<int>(std::round(Y + 1.402 * Cr));
                g = static_cast<int>(std::round(Y - 0.344136 * Cb - 0.714136 * Cr));
                b = static_cast<int>(std::round(Y + 1.772 * Cb));
            }

            r = std::clamp(r, 0, 255);
            g = std::clamp(g, 0, 255);
            b = std::clamp(b, 0, 255);

            // Store RGB as one packed integer: 0xRRGGBB
            image[y][x] = (r << 16) | (g << 8) | b;
        }
    }

    return image;
}