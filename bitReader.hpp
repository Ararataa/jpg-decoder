#include<iostream>

class BitReader{
	private:
		const std::vector<unsigned char>& data;
		size_t& position;
		unsigned int buffer = 0;
		int bits = 0;
	public:
		BitReader(const std::vector<unsigned char>&, size_t&);
		int getBit();
		int getBits(int);
};