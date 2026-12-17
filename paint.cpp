// Roll number: BSCS26038
// Name: Ahmad Rouf
// CS26B Programming Fundamentals - Paint Project

#include "picture.h"
#include "helper.h"
#include <iostream>
#include <fstream>

using namespace std;

struct RGB {
    unsigned char r, g, b;
};

Picture img;
RGB currentColor = {0, 0, 0};
int brushSize = 4;

// Make a colour. Values must stay between 0 and 255.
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

// Put one pixel on the picture.
void set_pixel(Picture& p, int x, int y, RGB color) {
    if (x >= 0 && x < p.W && y >= 0 && y < p.H) {
        p.pic[y][x][0] = color.r;
        p.pic[y][x][1] = color.g;
        p.pic[y][x][2] = color.b;
    }
}

// Read one pixel.
RGB get_pixel(Picture& p, int x, int y) {
    RGB color = make_color(255, 255, 255);
    if (x >= 0 && x < p.W && y >= 0 && y < p.H) {
        color.r = p.pic[y][x][0];
        color.g = p.pic[y][x][1];
        color.b = p.pic[y][x][2];
    }
    return color;
}

// Make a blank picture.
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

// Read a 4-byte number from a BMP header.
int read_int_le(unsigned char data[], int start) {
    int value = 0;
    value = data[start] + data[start + 1] * 256;
    value = value + data[start + 2] * 65536;
    value = value + data[start + 3] * 16777216;
    return value;
}

// Write a number as four bytes.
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

// Load a 24-bit BMP picture.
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

// Save the picture as a 24-bit BMP file.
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

// Stretch: change the width and height of the picture.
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

// Scale: make the picture smaller or bigger.
void scale(Picture& p, double factor) {
    int newW = (int)(p.W * factor);
    int newH = (int)(p.H * factor);
    stretch(p, newW, newH);
}

// Crop: keep only the selected part of the picture.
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

// Find the positive value of a number without using abs().
int positive(int number) {
    if (number < 0) return -number;
    return number;
}

// Draw a simple line using small steps.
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

// Draw a rectangle using four lines.
void rectangle(Picture& p, int x1, int y1, int x2, int y2, RGB color, int thickness = 1) {
    line(p, x1, y1, x2, y1, color, thickness);
    line(p, x1, y2, x2, y2, color, thickness);
    line(p, x1, y1, x1, y2, color, thickness);
    line(p, x2, y1, x2, y2, color, thickness);
}

// Draw a circle using its equation. This draws the outside edge.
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

// Draw a triangle using three lines.
void triangle(Picture& p, int x1, int y1, int x2, int y2, int x3, int y3, RGB color, int thickness = 1) {
    line(p, x1, y1, x2, y2, color, thickness);
    line(p, x2, y2, x3, y3, color, thickness);
    line(p, x3, y3, x1, y1, color, thickness);
}

// Draw the upper half of a circle as an arc.
void arc(Picture& p, int cx, int cy, int radius, int startAngle, int endAngle, RGB color, int thickness = 1) {
    if (radius < 1) return;
    // A simple upper semicircle; angles are kept in the function interface.
    int x = -radius;
    while (x <= radius) {
        int y = 0;
        while (y <= radius) {
            int distance = x * x + y * y;
            int r1 = radius - thickness;
            if (r1 < 0) r1 = 0;
            if (distance <= radius * radius && distance >= r1 * r1) {
                set_pixel(p, cx + x, cy - y, color);
            }
            y++;
        }
        x++;
    }
}

// Select a shape: 1 rectangle, 2 circle, 3 triangle, 4 line, 5 arc.
void shape(Picture& p, int type, int x1, int y1, int x2, int y2, RGB color) {
    if (type == 1) {
        rectangle(p, x1, y1, x2, y2, color, 2);
    }
    else if (type == 2) {
        int dx = positive(x2 - x1);
        int dy = positive(y2 - y1);
        int radius = dx;
        if (dy > radius) radius = dy;
        circle(p, x1, y1, radius, color, 2);
    }
    else if (type == 3) {
        triangle(p, x1, y2, (x1 + x2) / 2, y1, x2, y2, color, 2);
    }
    else if (type == 4) {
        line(p, x1, y1, x2, y2, color, 2);
    }
    else if (type == 5) {
        int dx = positive(x2 - x1);
        int dy = positive(y2 - y1);
        int radius = dx;
        if (dy > radius) radius = dy;
        arc(p, x1, y1, radius, 0, 180, color, 2);
    }
}

// Add a border around the picture.
void border(Picture& p, RGB color, int thickness) {
    int i = 0;
    while (i < thickness && i * 2 < p.W && i * 2 < p.H) {
        rectangle(p, i, i, p.W - 1 - i, p.H - 1 - i, color, 1);
        i++;
    }
}

// Add a thicker frame around the picture.
void frame(Picture& p, RGB color, int thickness) {
    int i = 0;
    while (i < thickness && i < p.W && i < p.H) {
        int y = i;
        while (y < p.H - i) {
            set_pixel(p, i, y, color);
            set_pixel(p, p.W - 1 - i, y, color);
            y++;
        }
        int x = i;
        while (x < p.W - i) {
            set_pixel(p, x, i, color);
            set_pixel(p, x, p.H - 1 - i, color);
            x++;
        }
        i++;
    }
}

// Flip the picture from left to right.
void mirror(Picture& p) {
    int y = 0;
    while (y < p.H) {
        int x = 0;
        while (x < p.W / 2) {
            int other = p.W - 1 - x;
            int c = 0;
            while (c < 3) {
                unsigned char temp = p.pic[y][x][c];
                p.pic[y][x][c] = p.pic[y][other][c];
                p.pic[y][other][c] = temp;
                c++;
            }
            x++;
        }
        y++;
    }
}

// Apply a colour tint to the picture.
void tint(Picture& p, RGB color, int amount) {
    if (amount < 0) amount = 0;
    if (amount > 100) amount = 100;
    int y = 0;
    while (y < p.H) {
        int x = 0;
        while (x < p.W) {
            int r = p.pic[y][x][0];
            int g = p.pic[y][x][1];
            int b = p.pic[y][x][2];
            p.pic[y][x][0] = (r * (100 - amount) + color.r * amount) / 100;
            p.pic[y][x][1] = (g * (100 - amount) + color.g * amount) / 100;
            p.pic[y][x][2] = (b * (100 - amount) + color.b * amount) / 100;
            x++;
        }
        y++;
    }
}

// Convert the picture to grey colours.
void grey(Picture& p) {
    int y = 0;
    while (y < p.H) {
        int x = 0;
        while (x < p.W) {
            int average = (p.pic[y][x][0] + p.pic[y][x][1] + p.pic[y][x][2]) / 3;
            p.pic[y][x][0] = average;
            p.pic[y][x][1] = average;
            p.pic[y][x][2] = average;
            x++;
        }
        y++;
    }
}

// Keep red and remove green and blue.
void red(Picture& p) {
    int y = 0;
    while (y < p.H) {
        int x = 0;
        while (x < p.W) {
            p.pic[y][x][1] = 0;
            p.pic[y][x][2] = 0;
            x++;
        }
        y++;
    }
}

// Draw simple text. This beginner version supports A, H, M, D, R, O, U and F.
void text(Picture& p, int x, int y, const char* message, RGB color, int size = 2) {
    int index = 0;
    while (message[index] != '\0') {
        char ch = message[index];
        int row = 0;
        while (row < 7) {
            int col = 0;
            while (col < 5) {
                bool draw = false;
                if (ch == 'A') {
                    if ((row == 0 && col > 0 && col < 4) || (row == 3 && col > 0 && col < 4) || (col == 0 && row > 0) || (col == 4 && row > 0)) draw = true;
                }
                else if (ch == 'H') {
                    if (col == 0 || col == 4 || row == 3) draw = true;
                }
                else if (ch == 'M') {
                    if (col == 0 || col == 4 || (row == col && row < 3) || (row + col == 4 && row < 3)) draw = true;
                }
                else if (ch == 'D') {
                    if (col == 0 || ((row == 0 || row == 6) && col < 4) || (col == 4 && row > 0 && row < 6)) draw = true;
                }
                else if (ch == 'R') {
                    if (col == 0 || (row == 0 && col < 4) || (row == 3 && col < 4) || (col == 4 && row > 0 && row < 3) || (row > 3 && col == row - 1)) draw = true;
                }
                else if (ch == 'O') {
                    if (((row == 0 || row == 6) && col > 0 && col < 4) || ((col == 0 || col == 4) && row > 0 && row < 6)) draw = true;
                }
                else if (ch == 'U') {
                    if ((col == 0 || col == 4) && row < 6) draw = true;
                    if (row == 6 && col > 0 && col < 4) draw = true;
                }
                else if (ch == 'F') {
                    if (col == 0 || row == 0 || row == 3) draw = true;
                }

                if (draw) {
                    int yy = 0;
                    while (yy < size) {
                        int xx = 0;
                        while (xx < size) {
                            set_pixel(p, x + col * size + xx, y + row * size + yy, color);
                            xx++;
                        }
                        yy++;
                    }
                }
                col++;
            }
            row++;
        }
        x = x + 6 * size;
        index++;
    }
}

// Read a number before opening the paint window.
int read_number(const char* message) {
    int number;
    cout << message;
    cin >> number;
    return number;
}

int main() {
    blank_picture(img, 800, 600, make_color(255, 255, 255));
    load_bmp("input.bmp", img);

    cout << "\n========== MY PAINT APPLICATION ==========\n";
    brushSize = read_number("Enter brush size (1 to 20): ");
    if (brushSize < 1) brushSize = 1;
    if (brushSize > 20) brushSize = 20;

    cout << "B Brush, E Eraser, L Line\n";
    cout << "R Rectangle, C Circle, T Triangle, A Arc\n";
    cout << "X Crop, M Mirror, O Border, F Frame\n";
    cout << "G Grey, D Red, I Blue tint, Y Text\n";
    cout << "U Stretch, Z Scale down, S Save, Q Quit\n";
    cout << "1-6 Change colour, [ ] Change brush size\n";
    cout << "Left mouse draws. Right mouse erases.\n";

    int tool = 0; // 0 brush, 1 eraser, 2 line, 3 rectangle, 4 circle, 5 triangle, 6 arc, 7 crop
    int startX = 0;
    int startY = 0;
    int oldX = 0;
    int oldY = 0;
    bool selecting = false;

    while (display(img, 60)) {
        Position mouse = get_mouse_pos();
        bool inside = mouse.x >= 0 && mouse.x < img.W && mouse.y >= 0 && mouse.y < img.H;

        // Select drawing tools.
        if (is_key_pressed('B')) tool = 0;
        if (is_key_pressed('E')) tool = 1;
        if (is_key_pressed('L')) tool = 2;
        if (is_key_pressed('R')) tool = 3;
        if (is_key_pressed('C')) tool = 4;
        if (is_key_pressed('T')) tool = 5;
        if (is_key_pressed('A')) tool = 6;
        if (is_key_pressed('X')) tool = 7;

        // Change colour.
        if (is_key_pressed('1')) currentColor = make_color(0, 0, 0);
        if (is_key_pressed('2')) currentColor = make_color(255, 0, 0);
        if (is_key_pressed('3')) currentColor = make_color(0, 120, 255);
        if (is_key_pressed('4')) currentColor = make_color(0, 170, 0);
        if (is_key_pressed('5')) currentColor = make_color(255, 150, 0);
        if (is_key_pressed('6')) currentColor = make_color(255, 255, 255);

        if (is_key_pressed(']') && brushSize < 30) brushSize++;
        if (is_key_pressed('[') && brushSize > 1) brushSize--;

        // Picture editing keys.
        if (is_key_pressed('M')) mirror(img);
        if (is_key_pressed('O')) border(img, currentColor, 8);
        if (is_key_pressed('F')) frame(img, currentColor, 18);
        if (is_key_pressed('G')) grey(img);
        if (is_key_pressed('D')) red(img);
        if (is_key_pressed('I')) tint(img, make_color(0, 80, 255), 25);
        if (is_key_pressed('Y')) text(img, 20, 20, "AHMAD ROUF", currentColor, 3);
        if (is_key_pressed('U')) stretch(img, img.W + img.W / 4, img.H + img.H / 4);
        if (is_key_pressed('Z')) scale(img, 0.8);
        if (is_key_pressed('S')) save_bmp("output.bmp", img);
        if (is_key_pressed('Q') || is_key_pressed(256)) {
            close_display();
            break;
        }

        // Mouse button pressed: remember the starting point.
        if (inside && is_mouse_left_pressed()) {
            startX = mouse.x;
            startY = mouse.y;
            oldX = mouse.x;
            oldY = mouse.y;
            selecting = true;
            if (tool == 0) set_pixel(img, mouse.x, mouse.y, currentColor);
            if (tool == 1) set_pixel(img, mouse.x, mouse.y, make_color(255, 255, 255));
        }

        // While mouse is held, draw brush or eraser.
        if (inside && is_mouse_left_down() && selecting) {
            if (tool == 0) {
                line(img, oldX, oldY, mouse.x, mouse.y, currentColor, brushSize);
                oldX = mouse.x;
                oldY = mouse.y;
            }
            if (tool == 1) {
                line(img, oldX, oldY, mouse.x, mouse.y, make_color(255, 255, 255), brushSize * 2);
                oldX = mouse.x;
                oldY = mouse.y;
            }
        }

        // When mouse is released, finish the selected shape or crop.
        if (selecting && !is_mouse_left_down()) {
            if (inside && tool >= 2 && tool <= 6) {
                int type = tool + 1;
                if (tool == 2) type = 4;
                if (tool == 3) type = 1;
                if (tool == 4) type = 2;
                if (tool == 5) type = 3;
                if (tool == 6) type = 5;
                shape(img, type, startX, startY, mouse.x, mouse.y, currentColor);
            }
            else if (inside && tool == 7) {
                int left = startX;
                int top = startY;
                int width = mouse.x - startX;
                int height = mouse.y - startY;
                if (width < 0) { left = mouse.x; width = -width; }
                if (height < 0) { top = mouse.y; height = -height; }
                crop(img, left, top, width + 1, height + 1);
            }
            selecting = false;
        }

        // Right mouse button works as an eraser.
        if (inside && is_mouse_right_down()) {
            set_pixel(img, mouse.x, mouse.y, make_color(255, 255, 255));
        }
    }

    return 0;
}
