#include<iostream>

class BitReader;

class JPEGdecoder {
	private:
		struct HuffmanTable {
			std::array<int, 17> count{0};
			std::vector<int> symbols;
		};

		struct Component {
			int id = 0;
			int h = 1;
			int v = 1;
			int quant = 0;
			int dc = 0;
			int ac = 0;
			int width = 0;
			int height = 0;
			std::vector<int> data;
			int previousDC = 0;
		};

		std::vector<unsigned char> file;
		size_t pos = 0;

		int width = 0;
		int height = 0;

		int maxH = 1;
		int maxV = 1;

		std::array<std::array<int, 64>, 4> quantTables;
		std::array<bool, 4> quantValid;

		std::array<std::array<HuffmanTable, 2>, 4> huffmanTables;

		std::vector<Component> components;

		int zigzag[64] = {
			0,  1,  8, 16,  9,  2,  3, 10,
			17, 24, 32, 25, 18, 11,  4,  5,
			12, 19, 26, 33, 40, 48, 41, 34,
			27, 20, 13,  6,  7, 14, 21, 28,
			35, 42, 49, 56, 57, 50, 43, 36,
			29, 22, 15, 23, 30, 37, 44, 51,
			58, 59, 52, 45, 38, 31, 39, 46,
			53, 60, 61, 54, 47, 55, 62, 63
		};

		int readByte();
		int readWord();
		int nextMarker();
		void skipSegment();
		void readDQT();
		void readDHT();
		void readSOF0();
		int decodeHuffman(BitReader&, const HuffmanTable&);
		int receiveExtend(BitReader&, int);
		void inverseDCT(const std::array<int, 64>&, int*);
		void decodeBlock(BitReader&, Component&, int*);
		void readSOS();
		void decodeScan();
		int getComponentPixel(const Component&, int, int);
	public:
		std::vector<std::vector<int> > decode(const std::string&);
		std::vector<std::vector<int> > createRGB();
};
