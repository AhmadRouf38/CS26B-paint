// Roll number: BSCS26038
// Name: Ahmad Rouf

#include "picture.h"
#include "helper.h"
#include <iostream>
#include <fstream>
using namespace std;

struct RGB { unsigned char r, g, b; };
Picture img;
RGB currentColor = {0, 0, 0};
int brushSize = 4;

RGB make_color(int r, int g, int b) {
    if (r < 0) r = 0;
    if (r > 255) r = 255;
    if (g < 0) g = 0;
    if (g > 255) g = 255;
    if (b < 0) b = 0;
    if (b > 255) b = 255;

    RGB color;
    color.r = r;
    color.g = g;
    color.b = b;
    return color;
}

void set_pixel(Picture& p, int x, int y, RGB color) {
    if (x >= 0 && x < p.W && y >= 0 && y < p.H) {
        p.pic[y][x][0] = color.r;
        p.pic[y][x][1] = color.g;
        p.pic[y][x][2] = color.b;
    }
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
    value = data[start] + data[start + 1] * 256;
    value = value + data[start + 2] * 65536;
    value = value + data[start + 3] * 16777216;
    return value;
}

void write_int_le(ofstream& file, int value) {
    unsigned char a = value % 256;
    unsigned char b = (value / 256) % 256;
    unsigned char c = (value / 65536) % 256;
    unsigned char d = (value / 16777216) % 256;
    file.put(a);
    file.put(b);
    file.put(c);
    file.put(d);
}

bool load_bmp(const char* filename, Picture& p) {
    ifstream file(filename, ios::binary);
    if (!file) {
        cout << "Image not found. Starting with a blank canvas.\n";
        return false;
    }

    unsigned char header[54];
    file.read((char*)header, 54);

    if (!file || header[0] != 'B' || header[1] != 'M') {
        cout << "Invalid BMP file.\n";
        return false;
    }

    int offset = read_int_le(header, 10);
    int width = read_int_le(header, 18);
    int height = read_int_le(header, 22);
    int bits = header[28] + header[29] * 256;
    int compression = read_int_le(header, 30);

    if (height < 0) height = -height;
    if (width <= 0 || height <= 0 || width > 1000 || height > 1000 || bits != 24 || compression != 0) {
        cout << "Only uncompressed 24-bit BMP images up to 1000 x 1000 are supported.\n";
        return false;
    }

    p.W = width;
    p.H = height;
    int padding = (4 - (width * 3) % 4) % 4;
    file.seekg(offset, ios::beg);

    int row = 0;
    while (row < height) {
        int y = height - 1 - row;
        int x = 0;
        while (x < width) {
            unsigned char pixel[3];
            file.read((char*)pixel, 3);
            if (!file) return false;
            p.pic[y][x][0] = pixel[2];
            p.pic[y][x][1] = pixel[1];
            p.pic[y][x][2] = pixel[0];
            x++;
        }
        file.seekg(padding, ios::cur);
        row++;
    }

    cout << "Image loaded successfully.\n";
    return true;
}

bool save_bmp(const char* filename, Picture& p) {
    ofstream file(filename, ios::binary);
    if (!file) {
        cout << "Cannot save the image.\n";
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
            file.put(p.pic[y][x][2]);
            file.put(p.pic[y][x][1]);
            file.put(p.pic[y][x][0]);
            x++;
        }
        int k = 0;
        while (k < padding) {
            file.put(zero);
            k++;
        }
        y--;
    }

    file.close();
    cout << "Image saved as " << filename << "\n";
    return true;
}

int positive(int number) {
    if (number < 0) return -number;
    return number;
}

void line(Picture& p, int x1, int y1, int x2, int y2, RGB color, int thickness = 1) {
    int dx = positive(x2 - x1);
    int dy = positive(y2 - y1);
    int steps = dx;
    if (dy > steps) steps = dy;
    if (steps == 0) steps = 1;

    int step = 0;
    while (step <= steps) {
        int x = x1 + (x2 - x1) * step / steps;
        int y = y1 + (y2 - y1) * step / steps;

        int a = -thickness / 2;
        while (a <= thickness / 2) {
            int b = -thickness / 2;
            while (b <= thickness / 2) {
                set_pixel(p, x + a, y + b, color);
                b++;
            }
            a++;
        }
        step++;
    }
}

void rectangle(Picture& p, int x1, int y1, int x2, int y2, RGB color, int thickness = 1) {
    line(p, x1, y1, x2, y1, color, thickness);
    line(p, x1, y2, x2, y2, color, thickness);
    line(p, x1, y1, x1, y2, color, thickness);
    line(p, x2, y1, x2, y2, color, thickness);
}

void circle(Picture& p, int cx, int cy, int radius, RGB color, int thickness = 1) {
    if (radius < 1) return;
    int y = -radius;
    while (y <= radius) {
        int x = -radius;
        while (x <= radius) {
            int distance = x * x + y * y;
            int r1 = radius - thickness;
            if (r1 < 0) r1 = 0;
            if (distance <= radius * radius && distance >= r1 * r1) {
                set_pixel(p, cx + x, cy + y, color);
            }
            x++;
        }
        y++;
    }
}

void triangle(Picture& p, int x1, int y1, int x2, int y2, int x3, int y3, RGB color, int thickness = 1) {
    line(p, x1, y1, x2, y2, color, thickness);
    line(p, x2, y2, x3, y3, color, thickness);
    line(p, x3, y3, x1, y1, color, thickness);
}

int main() {
    blank_picture(img, 800, 600, make_color(255, 255, 255));
    load_bmp("input.bmp", img);
    cout << "\n=== PAINT PART 1: BASIC TOOLS ===\n";
    cout << "B Brush, E Eraser, L Line\nR Rectangle, C Circle, T Triangle\n";
    cout << "1-6 Change colour, [ ] Brush size\nS Save, Q Quit\n";
    int tool = 0, sx = 0, sy = 0, ox = 0, oy = 0;
    bool drawing = false;
    while (display(img, 60)) {
        Position mouse = get_mouse_pos();
        bool inside = mouse.x >= 0 && mouse.x < img.W && mouse.y >= 0 && mouse.y < img.H;
        if (is_key_pressed('B')) tool = 0;
        if (is_key_pressed('E')) tool = 1;
        if (is_key_pressed('L')) tool = 2;
        if (is_key_pressed('R')) tool = 3;
        if (is_key_pressed('C')) tool = 4;
        if (is_key_pressed('T')) tool = 5;
        if (is_key_pressed('1')) currentColor = make_color(0,0,0);
        if (is_key_pressed('2')) currentColor = make_color(255,0,0);
        if (is_key_pressed('3')) currentColor = make_color(0,120,255);
        if (is_key_pressed('4')) currentColor = make_color(0,170,0);
        if (is_key_pressed('5')) currentColor = make_color(255,150,0);
        if (is_key_pressed('6')) currentColor = make_color(255,255,255);
        if (is_key_pressed(']') && brushSize < 30) brushSize++;
        if (is_key_pressed('[') && brushSize > 1) brushSize--;
        if (is_key_pressed('S')) save_bmp("part1_output.bmp", img);
        if (is_key_pressed('Q') || is_key_pressed(256)) { close_display(); break; }
        if (inside && is_mouse_left_pressed()) {
            sx = mouse.x; sy = mouse.y; ox = mouse.x; oy = mouse.y; drawing = true;
            if (tool == 0) set_pixel(img, mouse.x, mouse.y, currentColor);
            if (tool == 1) set_pixel(img, mouse.x, mouse.y, make_color(255,255,255));
        }
        if (inside && is_mouse_left_down() && drawing) {
            if (tool == 0) line(img, ox, oy, mouse.x, mouse.y, currentColor, brushSize);
            if (tool == 1) line(img, ox, oy, mouse.x, mouse.y, make_color(255,255,255), brushSize*2);
            ox = mouse.x; oy = mouse.y;
        }
        if (drawing && !is_mouse_left_down()) {
            if (inside && tool == 2) line(img, sx, sy, mouse.x, mouse.y, currentColor, 2);
            if (inside && tool == 3) rectangle(img, sx, sy, mouse.x, mouse.y, currentColor, 2);
            if (inside && tool == 4) {
                int dx = positive(mouse.x-sx), dy = positive(mouse.y-sy);
                int radius = dx; if (dy > radius) radius = dy;
                circle(img, sx, sy, radius, currentColor, 2);
            }
            if (inside && tool == 5) triangle(img, sx, mouse.y, (sx+mouse.x)/2, sy, mouse.x, mouse.y, currentColor, 2);
            drawing = false;
        }
        if (inside && is_mouse_right_down()) set_pixel(img, mouse.x, mouse.y, make_color(255,255,255));
    }
    return 0;
}
