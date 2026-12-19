# JPG decoder

This JPEG file decoder was independently designed and implemented by Ararat Yesayan as part of his Master's thesis research in Applied Statistics and Data Science. The primary purpose of this software component is to provide an independent image-decoding utility that can be integrated into the Convolutional Neural Network (CNN) framework developed during the research.

The decoder is responsible for reading JPEG image files, processing their encoded data, and reconstructing the original image in a numerical pixel representation. The resulting image data is stored in a structured format using RGB color values, where each pixel is represented by its corresponding red, green, and blue intensity components.

The development of this utility is an important part of the broader objective of implementing computer vision and machine learning functionality without relying on external image-processing libraries. By developing the decoder independently, the author maintains direct control over the image-loading and preprocessing stages, ensuring compatibility with the custom neural network architecture.

The decoded pixel matrices serve as input data for subsequent image-processing operations, feature extraction, and CNN-based classification tasks. This implementation also provides an opportunity to study the underlying mathematical and computational principles of digital image representation and JPEG decompression.

All source code and implementation logic have been developed by Ararat Yesayan specifically for integration into his Master's thesis software framework.

## Getting started

To get it running you need C++17 standart support in your compiller if you have that support open the terminal and run the command
```bash
git clone https://github.com/Ararataa/jpg-decoder.git && cd jpg-decoder
```
This will clone repository to your computer. Then you can comile and run the decoder by commands
```bash
cmake .
```
This will create all necessary build files in current directory. Now you can just build the code and run it by commands

```bash
make && ./main
