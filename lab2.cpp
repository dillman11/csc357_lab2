#include <cstdio>
#include <fstream>
#include <cstring>
#include <cmath>
#include <string>

typedef unsigned short WORD;
typedef unsigned int DWORD;
typedef unsigned int LONG;
typedef unsigned char BYTE;

#pragma pack(push, 1)  // Pack structs to 1-byte alignment
struct tagBITMAPFILEHEADER
{
    WORD bfType; //specifies the file type
    DWORD bfSize; //specifies the size in bytes of the bitmap file
    WORD bfReserved1; //reserved; must be 0
    WORD bfReserved2; //reserved; must be 0
    DWORD bfOffBits; //species the offset in bytes from the bitmapfileheader to the
    //bitmap bits
};
struct tagBITMAPINFOHEADER
{
    DWORD biSize; //specifies the number of bytes required by the struct
    LONG biWidth; //specifies width in pixels
    LONG biHeight; //species height in pixels
    WORD biPlanes; //specifies the number of color planes, must be 1
    WORD biBitCount; //specifies the number of bit per pixel
    DWORD biCompression;//spcifies the type of compression
    DWORD biSizeImage; //size of image in bytes
    LONG biXPelsPerMeter; //number of pixels per meter in x axis
    LONG biYPelsPerMeter; //number of pixels per meter in y axis
    DWORD biClrUsed; //number of colors used by th ebitmap
    DWORD biClrImportant; //number of colors that are important
};
#pragma pack(pop)  // Restore default alignment

int main(int argc, char* argv[]){

    char* image_file = argv[1];
    char* output_file = argv[2];
    char* operation = argv[3];
    double cf = std::stod(argv[4]);
    
    tagBITMAPFILEHEADER* fh = new tagBITMAPFILEHEADER;
    tagBITMAPINFOHEADER* fi = new tagBITMAPINFOHEADER;

    FILE* infile = fopen(image_file, "rb");
    fread(fh, sizeof(*fh), 1, infile);
    fread(fi, sizeof(*fi), 1, infile);

    fseek(infile, fh->bfOffBits, SEEK_SET);
    
    // Use dynamic allocation instead of variable-length arrays
    BYTE* data = new BYTE[fi->biSizeImage];
    BYTE* target = new BYTE[fi->biSizeImage];
    fread(data, fi->biSizeImage, 1, infile);

    LONG padding = (4 - (fi->biWidth % 4)) % 4;
    LONG rw = (fi->biWidth * 3) + padding;

    for (LONG x = 0; x < fi->biWidth; x++){
        for (LONG y = 0; y < fi->biHeight; y++){

            LONG pos = (x * 3) + (y * rw);

            //Get colors for that pixel and turn to double
            BYTE r = data[pos];
            BYTE g = data[pos + 1];
            BYTE b = data[pos + 2];

            //Normalize pixels
            double norm_r = r / 255.0;
            double norm_g = g / 255.0;
            double norm_b = b / 255.0;
            
            if (strcmp(operation, "saturation") == 0 && (cf >= 0 && cf <= 1)){
                double average = (norm_r + norm_g + norm_b) / 3;

                norm_r = norm_r + (norm_r - average) * cf;
                norm_g = norm_g + (norm_g - average) * cf;
                norm_b = norm_b + (norm_b - average) * cf;
            }
            else if (strcmp(operation, "lightness") == 0 && (cf >= -1 && cf <= 1)){
                norm_r = norm_r + cf;
                norm_g = norm_g + cf;
                norm_b = norm_b + cf;
            }
            else if (strcmp(operation, "contrast") == 0 && (cf >= 0 && cf <= 100)){
                norm_r = pow(norm_r, cf);
                norm_g = pow(norm_g, cf);
                norm_b = pow(norm_b, cf);
            }
            
            // Keeps pixels between 0-1
            if (norm_r > 1) norm_r = 1;
            if (norm_r < 0) norm_r = 0;
            if (norm_g > 1) norm_g = 1;
            if (norm_g< 0) norm_g = 0;
            if (norm_b > 1) norm_b = 1;
            if (norm_b < 0) norm_b = 0;
            
            //convert back to BYTE
            target[pos] = (BYTE)(norm_r * 255.0);
            target[pos+1] = (BYTE)(norm_g * 255.0);
            target[pos+2] = (BYTE)(norm_b * 255.0);

        }
    }
    
    // Write the processed image to a new file
    FILE* outfile = fopen(output_file, "wb");
    if (outfile) {
        // Write headers
        fwrite(fh, sizeof(*fh), 1, outfile);
        fwrite(fi, sizeof(*fi), 1, outfile);
        
        // Write pixel data
        fseek(outfile, fh->bfOffBits, SEEK_SET);
        fwrite(target, fi->biSizeImage, 1, outfile);
        fclose(outfile);
    }
    
    // Clean up memory
    delete[] data;
    delete[] target;
    delete fh;
    delete fi;
    fclose(infile);
    
    return 0;
}
