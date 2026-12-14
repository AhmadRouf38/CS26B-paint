
#include "picture.h"
#include "helper.h"
#include <iostream>
#include <fstream>
using namespace std;

Picture img;

 
bool load_bmp(const char* filename) {

    ifstream file(filename, ios::binary);

    if (!file) {
        cout << "Cannot open BMP file!\n";
        return false;
    }

    unsigned char header[54];

    file.read((char*)header, 54);

    if (!file || header[0] != 'B' || header[1] != 'M') {
        cout << "Invalid BMP file!\n";
        return false;
    }

    int width = *(int*)&header[18];
    int height = *(int*)&header[22];
    short bits = *(short*)&header[28];

    if (bits != 24 || width <= 0 || height == 0 ||
        width > 400 || height > 300) {
        cout << "Unsupported BMP image!\n";
        return false;
    }

    img.W = width;
    img.H = (height < 0) ? -height : height;

    int padding = (4 - (width * 3) % 4) % 4;

    int offset = *(int*)&header[10];

    file.seekg(offset, ios::beg);

    int y = 0;

    while (y < img.H) {

        int row = (height > 0) ? img.H - 1 - y : y;

        int x = 0;

        while (x < img.W) {

            unsigned char pixel[3];

            file.read((char*)pixel, 3);

            if (!file) {
                cout << "Error reading pixels!\n";
                return false;
            }

            img.pic[row][x][0] = pixel[2];
            img.pic[row][x][1] = pixel[1];
            img.pic[row][x][2] = pixel[0];

            x++;
        }

        file.seekg(padding, ios::cur);

        y++;
    }

    file.close();

    cout << "BMP image loaded successfully!\n";

    return true;
}

int main() {

   
    load_bmp("input.bmp");

    cout << "Hold left mouse: paint | Click: print position | Q: quit\n";

    while (display(img, 60)) {

        // is_key_pressed: true only ONCE per key press
        if (is_key_pressed('Q')) {
            close_display();
        }

        // is_mouse_left_pressed: true only in the one frame the button goes down
        if (is_mouse_left_pressed()) {
            Position pos = get_mouse_pos();

            cout << "Clicked at " << pos.x << ", " << pos.y
                << " after " << get_time() << " seconds\n";
        }

        // is_mouse_left_down: true in EVERY frame while the button is held
        if (is_mouse_left_down()) {
            Position pos = get_mouse_pos();

            // 5x5 patch (25 pixels around cursor), clamped to image bounds
            int dy = -2;

            while (dy <= 2) {

                int dx = -2;

                while (dx <= 2) {

                    int px = pos.x + dx;
                    int py = pos.y + dy;

                    if (px >= 0 && px < img.W && py >= 0 && py < img.H) {

                        img.pic[py][px][0] = 255;
                        img.pic[py][px][1] = 255;
                        img.pic[py][px][2] = 0;
                    }

                    dx++;
                }

                dy++;
            }
        }
    }

    return 0;      
}

/*
Build and run on Windows:

g++ paint.cpp helper.cpp -o paint_app.exe -IC:/raylib/raylib/src -LC:/raylib/raylib/src -lraylib -lopengl32 -lgdi32 -lwinmm

./paint_app.exe

Build and run on macOS:

g++ -std=c++17 paint.cpp helper.cpp -o paint_app -I$(brew --prefix)/include -L$(brew --prefix)/lib -lraylib

./paint_app

Build and run on Linux:

g++ -std=c++17 -O2 paint.cpp helper.cpp -o paint_app -lraylib -lGL -lm -lpthread -ldl -lrt -lX11

./paint_app
*/
