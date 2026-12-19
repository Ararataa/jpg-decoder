#include "bitReader.hpp"
#include <fstream>
#include <vector>
#include <array>
#include <cmath>
#include <algorithm>
#include <stdexcept>
#include <iterator>
BitReader::BitReader(const std::vector<unsigned char>& d, size_t& p)
	: data(d), position(p) {}

int BitReader::getBit() {
	if (bits == 0) {
		if (position >= data.size())
            throw std::runtime_error("Unexpected end of entropy data");

        int value = data[position++];

        if (value == 0xFF) {
            if (position >= data.size())
                throw std::runtime_error("Invalid entropy data");
            
			int next = data[position++];

            if (next != 0x00)
                throw std::runtime_error("Restart markers are not supported");
        }

        buffer = value;
        bits = 8;
    }

    int result = (buffer >> 7) & 1;

    buffer <<= 1;
    --bits;

    return result;
}

int BitReader::getBits(int count) {
    int result = 0;

    for (int i = 0; i < count; ++i)
        result = (result << 1) | getBit();

    return result;
}