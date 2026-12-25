// Roll number: BSCS26038
// Name: Ahmad Rouf 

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
 
RGB get_pixel(Picture& p, int x, int y) {
    RGB color = make_color(255, 255, 255);
    if (x >= 0 && x < p.W && y >= 0 && y < p.H) {
        color.r = p.pic[y][x][0];
        color.g = p.pic[y][x][1];
        color.b = p.pic[y][x][2];
    }
    return color;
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


void arc(Picture& p, int cx, int cy, int radius, int startAngle, int endAngle, RGB color, int thickness = 1) {
    if (radius < 1) return;
    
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


void border(Picture& p, RGB color, int thickness) {
    int i = 0;
    while (i < thickness && i * 2 < p.W && i * 2 < p.H) {
        rectangle(p, i, i, p.W - 1 - i, p.H - 1 - i, color, 1);
        i++;
    }
}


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


int read_number(const char* message) {
    int number;
    cout << message;
    cin >> number;
    return number;
}

// ---------------- ON-SCREEN PAINT TOOLBAR ----------------
const int TOOLBAR_HEIGHT = 90;

void draw_char(Picture& p, int x, int y, char ch, RGB color) {
    const char* a[7] = {"00000","00000","00000","00000","00000","00000","00000"};
    switch (ch) {
        case 'B': { const char* v[]={"11110","10001","10001","11110","10001","10001","11110"}; for(int i=0;i<7;i++) a[i]=v[i]; break; }
        case 'R': { const char* v[]={"11110","10001","10001","11110","10100","10010","10001"}; for(int i=0;i<7;i++) a[i]=v[i]; break; }
        case 'U': { const char* v[]={"10001","10001","10001","10001","10001","10001","01110"}; for(int i=0;i<7;i++) a[i]=v[i]; break; }
        case 'S': { const char* v[]={"01111","10000","10000","01110","00001","00001","11110"}; for(int i=0;i<7;i++) a[i]=v[i]; break; }
        case 'H': { const char* v[]={"10001","10001","10001","11111","10001","10001","10001"}; for(int i=0;i<7;i++) a[i]=v[i]; break; }
        case 'E': { const char* v[]={"11111","10000","10000","11110","10000","10000","11111"}; for(int i=0;i<7;i++) a[i]=v[i]; break; }
        case 'A': { const char* v[]={"01110","10001","10001","11111","10001","10001","10001"}; for(int i=0;i<7;i++) a[i]=v[i]; break; }
        case 'L': { const char* v[]={"10000","10000","10000","10000","10000","10000","11111"}; for(int i=0;i<7;i++) a[i]=v[i]; break; }
        case 'I': { const char* v[]={"11111","00100","00100","00100","00100","00100","11111"}; for(int i=0;i<7;i++) a[i]=v[i]; break; }
        case 'N': { const char* v[]={"10001","11001","10101","10101","10011","10001","10001"}; for(int i=0;i<7;i++) a[i]=v[i]; break; }
        case 'C': { const char* v[]={"01111","10000","10000","10000","10000","10000","01111"}; for(int i=0;i<7;i++) a[i]=v[i]; break; }
        case 'T': { const char* v[]={"11111","00100","00100","00100","00100","00100","00100"}; for(int i=0;i<7;i++) a[i]=v[i]; break; }
        case 'O': { const char* v[]={"01110","10001","10001","10001","10001","10001","01110"}; for(int i=0;i<7;i++) a[i]=v[i]; break; }
        case 'G': { const char* v[]={"01111","10000","10000","10111","10001","10001","01110"}; for(int i=0;i<7;i++) a[i]=v[i]; break; }
        case 'M': { const char* v[]={"10001","11011","10101","10101","10001","10001","10001"}; for(int i=0;i<7;i++) a[i]=v[i]; break; }
        case 'P': { const char* v[]={"11110","10001","10001","11110","10000","10000","10000"}; for(int i=0;i<7;i++) a[i]=v[i]; break; }
        case 'D': { const char* v[]={"11110","10001","10001","10001","10001","10001","11110"}; for(int i=0;i<7;i++) a[i]=v[i]; break; }
        case 'F': { const char* v[]={"11111","10000","10000","11110","10000","10000","10000"}; for(int i=0;i<7;i++) a[i]=v[i]; break; }
        case 'X': { const char* v[]={"10001","10001","01010","00100","01010","10001","10001"}; for(int i=0;i<7;i++) a[i]=v[i]; break; }
        case '+': { const char* v[]={"00000","00100","00100","11111","00100","00100","00000"}; for(int i=0;i<7;i++) a[i]=v[i]; break; }
        case '-': { const char* v[]={"00000","00000","00000","11111","00000","00000","00000"}; for(int i=0;i<7;i++) a[i]=v[i]; break; }
    }
    for (int yy=0; yy<7; yy++) for (int xx=0; xx<5; xx++)
        if (a[yy][xx]=='1') set_pixel(p,x+xx,y+yy,color);
}

void draw_word(Picture& p, int x, int y, const char* word, RGB color) {
    int i=0;
    while(word[i]!='\0') { draw_char(p,x+i*6,y,word[i],color); i++; }
}

void draw_tool_button(Picture& p, int x, int y, int w, int h,
                      const char* label, bool selected) {
    RGB bg = selected ? make_color(170,210,255) : make_color(235,238,242);
    rectangle(p,x,y,x+w,y+h,make_color(80,90,105),1);
    int yy=y+1; while(yy<y+h) { int xx=x+1; while(xx<x+w) { set_pixel(p,xx,yy,bg); xx++; } yy++; }
    int textW=0; while(label[textW]!='\0') textW++;
    int tx=x+(w-textW*6+1)/2;
    draw_word(p,tx,y+((h-7)/2),label,make_color(20,30,45));
}

void draw_toolbar(Picture& p, int tool, int brushSize) {
    int y=0; while(y<TOOLBAR_HEIGHT) { int x=0; while(x<p.W) { set_pixel(p,x,y,make_color(248,249,252)); x++; } y++; }
    rectangle(p,0,0,p.W-1,TOOLBAR_HEIGHT-1,make_color(90,100,115),2);
    const char* names[10]={"BRUSH","ERASE","LINE","RECT","CIRCLE","TRI","ARC","CROP","MIRROR","SAVE"};
    int i=0;
    while(i<10) { draw_tool_button(p,5+i*79,5,74,32,names[i],tool==i); i++; }
    // Color palette
    RGB colors[6]={make_color(0,0,0),make_color(255,0,0),make_color(0,120,255),make_color(0,170,0),make_color(255,150,0),make_color(255,255,255)};
    i=0; while(i<6) { int x=8+i*38; rectangle(p,x,48,x+29,78,make_color(60,60,60),1); int yy=49; while(yy<78) { int xx=x+1; while(xx<37+i*38) { set_pixel(p,xx,yy,colors[i]); xx++; } yy++; } i++; }
    draw_tool_button(p,245,47,38,32,"-",false);
    draw_tool_button(p,286,47,38,32,"+",false);
    draw_word(p,330,59,"SIZE",make_color(20,30,45));
    draw_tool_button(p,365,47,62,32,"CLEAR",false);
    draw_tool_button(p,431,47,55,32,"GREY",false);
    draw_tool_button(p,490,47,48,32,"RED",false);
    draw_tool_button(p,542,47,55,32,"TINT",false);
    draw_tool_button(p,601,47,58,32,"BORDER",false);
    draw_tool_button(p,663,47,55,32,"FRAME",false);
    draw_tool_button(p,722,47,70,32,"TEXT",false);
}

void save_canvas_only(Picture& p) {
    static Picture clean;
    clean.W=p.W;
    clean.H=p.H-TOOLBAR_HEIGHT;
    if(clean.H<1) return;
    int y=0;
    while(y<clean.H) { int x=0; while(x<clean.W) {
        clean.pic[y][x][0]=p.pic[y+TOOLBAR_HEIGHT][x][0];
        clean.pic[y][x][1]=p.pic[y+TOOLBAR_HEIGHT][x][1];
        clean.pic[y][x][2]=p.pic[y+TOOLBAR_HEIGHT][x][2];
        x++;
    } y++; }
    save_bmp("output.bmp",clean);
}

int main() {
    blank_picture(img,800,600,make_color(255,255,255));
    load_bmp("input.bmp",img);

    int tool=0;
    int startX=0, startY=0, oldX=0, oldY=0;
    bool selecting=false;

    while(display(img,60)) {
        Position mouse=get_mouse_pos();
        bool insideCanvas=(mouse.x>=0 && mouse.x<img.W && mouse.y>=TOOLBAR_HEIGHT && mouse.y<img.H);

        // All toolbar buttons are selected with the LEFT mouse button.
        if(is_mouse_left_pressed() && mouse.y>=0 && mouse.y<TOOLBAR_HEIGHT) {
            if(mouse.y<42) {
                int chosen=(mouse.x-5)/79;
                if(mouse.x>=5 && chosen>=0 && chosen<10) {
                    if(chosen==9) save_canvas_only(img);
                    else if(chosen==8) mirror(img);
                    else tool=chosen;
                }
            } else {
                if(mouse.x>=8 && mouse.x<236) {
                    int c=(mouse.x-8)/38;
                    if(c==0) currentColor=make_color(0,0,0);
                    if(c==1) currentColor=make_color(255,0,0);
                    if(c==2) currentColor=make_color(0,120,255);
                    if(c==3) currentColor=make_color(0,170,0);
                    if(c==4) currentColor=make_color(255,150,0);
                    if(c==5) currentColor=make_color(255,255,255);
                }
                if(mouse.x>=245 && mouse.x<=283 && brushSize>1) brushSize--;
                if(mouse.x>=286 && mouse.x<=324 && brushSize<30) brushSize++;
                if(mouse.x>=365 && mouse.x<=427) blank_picture(img,img.W,img.H,make_color(255,255,255));
                if(mouse.x>=431 && mouse.x<=486) grey(img);
                if(mouse.x>=490 && mouse.x<=538) red(img);
                if(mouse.x>=542 && mouse.x<=597) tint(img,make_color(0,80,255),25);
                if(mouse.x>=601 && mouse.x<=659) border(img,currentColor,8);
                if(mouse.x>=663 && mouse.x<=718) frame(img,currentColor,18);
                if(mouse.x>=722 && mouse.x<=792) text(img,20,TOOLBAR_HEIGHT+20,"AHMAD ROUF",currentColor,3);
            }
        }

        if(insideCanvas && is_mouse_left_pressed()) {
            startX=mouse.x; startY=mouse.y-TOOLBAR_HEIGHT;
            oldX=startX; oldY=startY; selecting=true;
            if(tool==0) set_pixel(img,mouse.x,mouse.y,currentColor);
            if(tool==1) set_pixel(img,mouse.x,mouse.y,make_color(255,255,255));
        }
        if(insideCanvas && is_mouse_left_down() && selecting) {
            if(tool==0) { line(img,oldX,oldY+TOOLBAR_HEIGHT,mouse.x,mouse.y,currentColor,brushSize); oldX=mouse.x; oldY=mouse.y-TOOLBAR_HEIGHT; }
            if(tool==1) { line(img,oldX,oldY+TOOLBAR_HEIGHT,mouse.x,mouse.y,make_color(255,255,255),brushSize*2); oldX=mouse.x; oldY=mouse.y-TOOLBAR_HEIGHT; }
        }
        if(selecting && !is_mouse_left_down()) {
            if(insideCanvas && tool>=2 && tool<=6) {
                int x2=mouse.x, y2=mouse.y-TOOLBAR_HEIGHT;
                if(tool==2) line(img,startX,startY+TOOLBAR_HEIGHT,x2,mouse.y,currentColor,2);
                if(tool==3) rectangle(img,startX,startY+TOOLBAR_HEIGHT,x2,mouse.y,currentColor,2);
                if(tool==4) { int dx=positive(x2-startX),dy=positive(y2-startY); int r=dx; if(dy>r) r=dy; circle(img,startX,startY+TOOLBAR_HEIGHT,r,currentColor,2); }
                if(tool==5) triangle(img,startX,startY+TOOLBAR_HEIGHT,(startX+x2)/2,(startY+y2)/2+TOOLBAR_HEIGHT,x2,mouse.y,currentColor,2);
                if(tool==6) { int dx=positive(x2-startX),dy=positive(y2-startY); int r=dx; if(dy>r) r=dy; arc(img,startX,startY+TOOLBAR_HEIGHT,r,0,180,currentColor,2); }
            }
            if(insideCanvas && tool==7) {
                int left=startX, top=startY, width=mouse.x-startX, height=(mouse.y-TOOLBAR_HEIGHT)-startY;
                if(width<0){left=mouse.x;width=-width;} if(height<0){top=mouse.y-TOOLBAR_HEIGHT;height=-height;}
                // Crop only the drawing area and keep the toolbar at the top.
                static Picture cropped;
                int newW=width+1, newH=height+1;
                if(newW>0 && newH>0 && newW<=1000 && newH+TOOLBAR_HEIGHT<=1000) {
                    cropped.W=newW;
                    cropped.H=newH+TOOLBAR_HEIGHT;
                    int yy=0;
                    while(yy<TOOLBAR_HEIGHT) {
                        int xx=0;
                        while(xx<newW) {
                            cropped.pic[yy][xx][0]=img.pic[yy][xx][0];
                            cropped.pic[yy][xx][1]=img.pic[yy][xx][1];
                            cropped.pic[yy][xx][2]=img.pic[yy][xx][2];
                            xx++;
                        }
                        yy++;
                    }
                    yy=0;
                    while(yy<newH) {
                        int xx=0;
                        while(xx<newW) {
                            cropped.pic[yy+TOOLBAR_HEIGHT][xx][0]=img.pic[top+yy+TOOLBAR_HEIGHT][left+xx][0];
                            cropped.pic[yy+TOOLBAR_HEIGHT][xx][1]=img.pic[top+yy+TOOLBAR_HEIGHT][left+xx][1];
                            cropped.pic[yy+TOOLBAR_HEIGHT][xx][2]=img.pic[top+yy+TOOLBAR_HEIGHT][left+xx][2];
                            xx++;
                        }
                        yy++;
                    }
                    img.W=cropped.W; img.H=cropped.H;
                    yy=0;
                    while(yy<img.H) {
                        int xx=0;
                        while(xx<img.W) {
                            img.pic[yy][xx][0]=cropped.pic[yy][xx][0];
                            img.pic[yy][xx][1]=cropped.pic[yy][xx][1];
                            img.pic[yy][xx][2]=cropped.pic[yy][xx][2];
                            xx++;
                        }
                        yy++;
                    }
                }
            }
            selecting=false;
        }

        // Right mouse button is also a quick eraser.
        if(insideCanvas && is_mouse_right_down())
            line(img,mouse.x,mouse.y,mouse.x,mouse.y,make_color(255,255,255),brushSize*2);

        if(is_key_pressed('S')) save_canvas_only(img);
        if(is_key_pressed('Q') || is_key_pressed(256)) { close_display(); break; }

        draw_toolbar(img,tool,brushSize);
    }
    return 0;
}
