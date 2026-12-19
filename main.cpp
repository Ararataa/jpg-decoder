#include <iostream>
#include "decoder.hpp"

int main()
{
    try
    {
        JPEGdecoder decoder;

        std::vector<std::vector<int> > image =
            decoder.decode("image.jpg");

        std::cout << "Image loaded successfully!\n";

        std::cout << "Height: " << image.size() << '\n';
        std::cout << "Width: " << image[0].size() << '\n';

        int pixel = image[0][0];

        int red   = (pixel >> 16) & 255;
        int green = (pixel >> 8) & 255;
        int blue  = pixel & 255;

        std::cout << red << " "
                  << green << " "
                  << blue << '\n';
    }
    catch (const std::exception& e)
    {
        std::cerr << "Error: " << e.what() << '\n';
    }

    return 0;
}