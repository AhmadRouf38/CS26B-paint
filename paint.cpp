// Roll number: BSCS26038 
//Name : Ahmad Rouf

#include "picture.h"
#include "helper.h"

#include <iostream>
#include <fstream>
#include <cmath>
#include <cstdlib>
#include <cstring>

using namespace std;

struct RGB {
    unsigned char r, g, b;
};

Picture img;
 
RGB make_color(int r, int g, int b) {
    RGB c;
    if (r < 0) r = 0;
    if (r > 255) r = 255;
    if (g < 0) g = 0;
    if (g > 255) g = 255;
    if (b < 0) b = 0;
    if (b > 255) b = 255;

    c.r = (unsigned char)r;
    c.g = (unsigned char)g;
    c.b = (unsigned char)b;
    return c;
}

void set_pixel(Picture& p, int x, int y, RGB c) {
    if (x >= 0 && x < p.W && y >= 0 && y < p.H) {
        p.pic[y][x][0] = c.r;
        p.pic[y][x][1] = c.g;
        p.pic[y][x][2] = c.b;
    }
}

RGB get_pixel(Picture& p, int x, int y) {
    RGB c = make_color(255, 255, 255);
    if (x >= 0 && x < p.W && y >= 0 && y < p.H) {
        c.r = p.pic[y][x][0];
        c.g = p.pic[y][x][1];
        c.b = p.pic[y][x][2];
    }
    return c;
}

void blank_picture(Picture& p, int w, int h, RGB background) {
    if (w < 1) w = 1;
    if (h < 1) h = 1;
    if (w > 1000) w = 1000;
    if (h > 1000) h = 1000;

    p.W = w;
    p.H = h;

    int y = 0;
    while (y < p.H) {
        int x = 0;
        while (x < p.W) {
            set_pixel(p, x, y, background);
            x++;
        }
        y++;
    }
}

 

int read_int_le(unsigned char data[], int start) {
    int value = 0;
    value |= (int)data[start];
    value |= (int)data[start + 1] << 8;
    value |= (int)data[start + 2] << 16;
    value |= (int)data[start + 3] << 24;
    return value;
}

void write_int_le(ofstream& file, int value) {
    unsigned char bytes[4];
    bytes[0] = (unsigned char)(value & 255);
    bytes[1] = (unsigned char)((value >> 8) & 255);
    bytes[2] = (unsigned char)((value >> 16) & 255);
    bytes[3] = (unsigned char)((value >> 24) & 255);
    file.write((char*)bytes, 4);
}

bool load_bmp(const char* filename, Picture& p) {
    ifstream file(filename, ios::binary);
    if (!file) {
        cout << "Could not open " << filename << ". Starting with a blank canvas.\n";
        return false;
    }

    unsigned char header[54];
    file.read((char*)header, 54);

    if (!file || header[0] != 'B' || header[1] != 'M') {
        cout << "This is not a valid BMP file.\n";
        return false;
    }

    int offset = read_int_le(header, 10);
    int width = read_int_le(header, 18);
    int signedHeight = read_int_le(header, 22);
    int bits = (int)header[28] + (int)header[29] * 256;
    int compression = read_int_le(header, 30);

    if (bits != 24 || compression != 0 || width <= 0 ||
        signedHeight == 0 || width > 1000 ||
        signedHeight > 1000 || signedHeight < -1000) {
        cout << "Only uncompressed 24-bit BMP images up to 1000 x 1000 are supported.\n";
        return false;
    }

    int height = signedHeight;
    if (height < 0) height = -height;

    p.W = width;
    p.H = height;

    int padding = (4 - (width * 3) % 4) % 4;
    file.seekg(offset, ios::beg);

    int fileY = 0;
    while (fileY < height) {
        int y;
        if (signedHeight > 0) y = height - 1 - fileY;
        else y = fileY;

        int x = 0;
        while (x < width) {
            unsigned char pixel[3];
            file.read((char*)pixel, 3);
            if (!file) {
                cout << "The BMP pixel data is incomplete.\n";
                return false;
            }

            // BMP stores blue, green, red.
            p.pic[y][x][0] = pixel[2];
            p.pic[y][x][1] = pixel[1];
            p.pic[y][x][2] = pixel[0];
            x++;
        }

        file.seekg(padding, ios::cur);
        fileY++;
    }

    cout << "Image loaded: " << p.W << " x " << p.H << "\n";
    return true;
}

bool save_bmp(const char* filename, Picture& p) {
    ofstream file(filename, ios::binary);
    if (!file) {
        cout << "Could not create the output BMP file.\n";
        return false;
    }

    int padding = (4 - (p.W * 3) % 4) % 4;
    int imageSize = (p.W * 3 + padding) * p.H;
    int fileSize = 54 + imageSize;

    file.put('B');
    file.put('M');
    write_int_le(file, fileSize);
    write_int_le(file, 0);
    write_int_le(file, 54);

    write_int_le(file, 40);
    write_int_le(file, p.W);
    write_int_le(file, p.H);
    file.put(1);
    file.put(0);
    file.put(24);
    file.put(0);
    write_int_le(file, 0);
    write_int_le(file, imageSize);
    write_int_le(file, 2835);
    write_int_le(file, 2835);
    write_int_le(file, 0);
    write_int_le(file, 0);

    unsigned char zero = 0;
    int y = p.H - 1;
    while (y >= 0) {
        int x = 0;
        while (x < p.W) {
            unsigned char pixel[3];
            pixel[0] = p.pic[y][x][2];
            pixel[1] = p.pic[y][x][1];
            pixel[2] = p.pic[y][x][0];
            file.write((char*)pixel, 3);
            x++;
        }

        int k = 0;
        while (k < padding) {
            file.write((char*)&zero, 1);
            k++;
        }
        y--;
    }

    file.close();
    cout << "Saved as " << filename << "\n";
    return true;
}
 

// stretch: resize the image to the requested width and height.
void stretch(Picture& p, int newW, int newH) {
    if (newW < 1 || newH < 1 || newW > 1000 || newH > 1000) return;

    static Picture temp;
    temp.W = newW;
    temp.H = newH;

    int y = 0;
    while (y < newH) {
        int oldY = y * p.H / newH;
        int x = 0;
        while (x < newW) {
            int oldX = x * p.W / newW;
            temp.pic[y][x][0] = p.pic[oldY][oldX][0];
            temp.pic[y][x][1] = p.pic[oldY][oldX][1];
            temp.pic[y][x][2] = p.pic[oldY][oldX][2];
            x++;
        }
        y++;
    }

    p.W = newW;
    p.H = newH;
    y = 0;
    while (y < newH) {
        int x = 0;
        while (x < newW) {
            p.pic[y][x][0] = temp.pic[y][x][0];
            p.pic[y][x][1] = temp.pic[y][x][1];
            p.pic[y][x][2] = temp.pic[y][x][2];
            x++;
        }
        y++;
    }
}


void scale(Picture& p, double factor) {
    int newW = (int)(p.W * factor);
    int newH = (int)(p.H * factor);
    stretch(p, newW, newH);
}

void crop(Picture& p, int x, int y, int w, int h) {
    if (w <= 0 || h <= 0) return;

    int startX = x;
    int startY = y;
    int endX = x + w;
    int endY = y + h;

    if (startX < 0) startX = 0;
    if (startY < 0) startY = 0;
    if (endX > p.W) endX = p.W;
    if (endY > p.H) endY = p.H;

    int newW = endX - startX;
    int newH = endY - startY;
    if (newW <= 0 || newH <= 0) return;

    static Picture temp;
    temp.W = newW;
    temp.H = newH;

    int yy = 0;
    while (yy < newH) {
        int xx = 0;
        while (xx < newW) {
            temp.pic[yy][xx][0] = p.pic[startY + yy][startX + xx][0];
            temp.pic[yy][xx][1] = p.pic[startY + yy][startX + xx][1];
            temp.pic[yy][xx][2] = p.pic[startY + yy][startX + xx][2];
            xx++;
        }
        yy++;
    }

    p.W = newW;
    p.H = newH;
    yy = 0;
    while (yy < newH) {
        int xx = 0;
        while (xx < newW) {
            p.pic[yy][xx][0] = temp.pic[yy][xx][0];
            p.pic[yy][xx][1] = temp.pic[yy][xx][1];
            p.pic[yy][xx][2] = temp.pic[yy][xx][2];
            xx++;
        }
        yy++;
    }
}

 
int main() {
    blank_picture(img, 800, 600, make_color(255, 255, 255));
 
    load_bmp("input.bmp", img);

    cout << "Part 1 + Part 2: Basic Canvas and Image Operations\n";
    cout << "U = Stretch   Z = Scale down   S = Save   Q = Quit\n";

    while (display(img, 60)) {
        if (is_key_pressed('U')) {
            int newW = img.W + img.W / 4;
            int newH = img.H + img.H / 4;
            if (newW <= 1000 && newH <= 1000) {
                stretch(img, newW, newH);
            }
        }

        if (is_key_pressed('Z')) {
            scale(img, 0.8);
        }

        if (is_key_pressed('S')) {
            save_bmp("output.bmp", img);
        }

        if (is_key_pressed('Q') || is_key_pressed(256)) {
            close_display();
            break;
        }
    }

    return 0;
}
