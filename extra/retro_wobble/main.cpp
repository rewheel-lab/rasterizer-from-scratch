// 番外編「PS1 はなぜグニャグニャだったのか」の実験用プログラム
// ラスタライザー編 #11 までのレンダラー（深度バッファ、テクスチャ、透視補正、Vertex と ScreenVertex）で、レンガの廊下を描く
// 昔の作り方に戻す2つのスイッチ（透視補正を切る、頂点の画面の位置をピクセルの整数に丸める）と、床や壁を細かい三角形に分けるスイッチを、キーで切り替えて、揺れの正体を確かめる
// カメラは自動でゆっくり前に進む（キーでは動かさない）。1 = 1m。廊下は同じ模様がずっと続くので、いくら進んでも終わらない
// 切り替えは、#define ではなく変数（Settings）で行う
//
// 操作
//   P     … 透視補正の入り切り（切ると、UV を重心座標でそのまま混ぜる。アフィン）
//   S     … 頂点の画面の位置を、ピクセルの整数に丸めるかの入り切り
//   1〜5  … 床・壁・ポスターを、1枚あたり 1×1 / 2×2 / 4×4 / 8×8 / 16×16 の三角形に分ける
//   F     … 分けるのを、カメラに近い 4 タイル（8m）だけにするかの入り切り（先のタイルは 1×1 のまま）
//   E     … 当時の再現（透視補正なし、頂点を丸める）にする。分け方はそのまま
//   N     … 全部戻す（透視補正あり、丸めなし、1×1）
//   V     … 「今の絵」と「全部戻した絵」で、色がはっきり違うピクセルを光らせる（歪みや揺れで、どこが動いたかを見る）
//   T     … 頂点を1つ、毎フレーム追いかけて、丸める前と丸めたあとの位置をコンソールに出す
//   D     … 今のフレームの、割り算の回数を数えて出す
//   M     … 歪みの大きさを、分け方ごとに数える（カメラを 0〜8m の間で動かして、透視補正あり・なしの UV の差を数え、結果を表にして出す）
//   Space … 止める、動かす
//   R     … カメラを最初の位置に戻す
//   Esc   … 終わる
// 切り替えたときは、今の状態と、そのフレームの割り算の回数をコンソールに出す
// 画面の下の小さな四角の印は、今の状態（明るいのが選ばれている）。左から順に、P（透視補正）、S（丸め）、1〜5（分け方）、F、V、T、M（数えている間）
// Test program for the extra episode "Why Did PS1 Graphics Wobble?"
// Draw a brick hallway with the renderer from Rasterizer #11 (depth buffer, textures, perspective-correct interpolation, Vertex, and ScreenVertex).
// Use two switches to recreate older rendering methods (turn off perspective-correct interpolation and round vertex screen positions to integer pixels), plus a switch to split the floor and walls into smaller triangles. Change the switches with keys to find what causes the wobble.
// The camera moves forward slowly by itself. It does not move with keys. 1 = 1 m. The hallway repeats its pattern forever, so the camera never reaches the end.
// Change settings with the Settings variable, not with #define.
// 
// Controls
// P     ... Toggle perspective-correct interpolation (when off, interpolate UV directly with barycentric coordinates; this is affine interpolation)
// S     ... Toggle rounding vertex screen positions to integer pixels
// 1-5   ... Split the floor, walls, and posters into 1x1 / 2x2 / 4x4 / 8x8 / 16x16 triangles per rectangle
// F     ... Toggle splitting only the 4 nearby tiles (8 m) and leaving farther tiles at 1x1
// E     ... Recreate the old method (no perspective-correct interpolation, snapped vertices). Keep the current subdivision.
// N     ... Restore all settings (perspective-correct interpolation, no snapping, 1x1)
// V     ... Light up pixels whose colors differ between the current image and the fully restored image. This shows where distortion or wobble moves pixels.
// T     ... Track one vertex each frame and print its position before and after snapping to the console.
// D     ... Count and print the number of division operations in the current frame.
// M     ... Measure distortion for each subdivision. Move the camera from 0 to 8 m, measure the UV difference with and without perspective-correct interpolation, and print a table of results.
// Space ... Pause or resume
// R     ... Return the camera to its starting position
// Esc   ... Exit
// When a setting changes, print the current settings and the number of division operations in that frame to the console.
// The small squares at the bottom show the current settings. The selected one is brighter. From left to right: P (perspective-correct interpolation), S (snapping), 1-5 (subdivision), F, V, T, and M (while measuring).

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <numbers>
#include <sstream>
#include <string>
#include <vector>

#include "framework/canvas.h"

// 2つの小数の組。画面上の位置（ピクセルの間の位置も表せるように、小数で持つ）や、画像の UV 座標に使う
// A pair of floating-point numbers. Used for screen positions (including positions between pixels) and UV coordinates.
struct Vec2 {
    float x;
    float y;
};

// 3D の位置や向き。x が右、y が上、z が奥
// A 3D position or direction. x points right, y points up, and z points away.
struct Vec3 {
    float x;
    float y;
    float z;
};

Vec3 operator+(Vec3 a, Vec3 b) {
    return Vec3{a.x + b.x, a.y + b.y, a.z + b.z};
}

Vec3 operator-(Vec3 a, Vec3 b) {
    return Vec3{a.x - b.x, a.y - b.y, a.z - b.z};
}

// 3つの成分を、まとめて s 倍する
// Multiply all three components by s.
Vec3 operator*(Vec3 v, float s) {
    return Vec3{v.x * s, v.y * s, v.z * s};
}

// 内積。長さ1の向きどうしなら、向きのそろい具合になる
// Dot product. For two unit directions, it shows how closely they point the same way.
float dot(Vec3 a, Vec3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

// 外積。a にも b にも垂直な向きを返す
// Cross product. Returns a direction perpendicular to both a and b.
Vec3 cross(Vec3 a, Vec3 b) {
    return Vec3{
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x,
    };
}

float length(Vec3 v) {
    return std::sqrt(dot(v, v));
}

Vec3 normalize(Vec3 v) {
    return v * (1.0f / length(v));  // 長さで割って、長さを1にする / Divide by the length to make the length 1.
}

// 0xRRGGBB の形の数を Color にする。お絵かきソフトのカラーコードと同じ並びで、左の2桁が赤、真ん中が緑、右の2桁が青
// Convert a number in 0xRRGGBB format to Color. It uses the same order as color codes in drawing software: the left two digits are red, the middle two green, and the right two blue.
Color from_hex(uint32_t hex) {
    const uint8_t r = static_cast<uint8_t>((hex >> 16) & 0xFF);
    const uint8_t g = static_cast<uint8_t>((hex >> 8) & 0xFF);
    const uint8_t b = static_cast<uint8_t>(hex & 0xFF);
    return Color{r, g, b};
}

// (x, y) のピクセルを color にする
// Set the pixel at (x, y) to color.
void set_pixel(Canvas& canvas, int x, int y, Color color) {
    // 画面の外は何もしない。はみ出して pixels の外を書くと、プログラムが壊れるため
    // Do nothing outside the screen. Writing past pixels would break the program.
    if (x < 0 || x >= canvas.width || y < 0 || y >= canvas.height) {
        return;
    }
    canvas.pixels[y * canvas.width + x] = color;
}

// 四角形（x, y から幅 w、高さ h）を color で塗る。印を描くための道具
// Fill a rectangle from (x, y) with width w and height h using color. Used to draw the status marks.
void fill_rect(Canvas& canvas, int x, int y, int w, int h, Color color) {
    for (int v = 0; v < h; v++) {
        for (int u = 0; u < w; u++) {
            set_pixel(canvas, x + u, y + v, color);
        }
    }
}

// a から b へ向かう線から見て、p が右にあればプラス、左にあればマイナス、線の上なら 0 を返す
// 右と左は、画面に映った向きのまま。値の大きさは、a, b, p を頂点とする三角形の面積の2倍になっている
// Return a positive value if p is to the right of the directed line from a to b, negative if it is to the left, and 0 if it is on the line.
// Right and left follow the direction on screen. The magnitude is twice the area of the triangle with vertices a, b, and p.
float edge_function(Vec2 a, Vec2 b, Vec2 p) {
    return (b.x - a.x) * (p.y - a.y) - (b.y - a.y) * (p.x - a.x);
}

// 三角形の辺 a → b が、上の辺か左の辺かを返す。#04 と同じ
// Return whether the triangle edge a → b is a top or left edge. Same as in Rasterizer #04.
bool is_top_left(Vec2 a, Vec2 b) {
    const bool is_top = (a.y == b.y) && (b.x > a.x);
    const bool is_left = b.y < a.y;
    return is_top || is_left;
}

// 辺の値 e が、三角形の内側かを返す。#04 と同じ
// Return whether the edge value e is inside the triangle. Same as in Rasterizer #04.
bool covers(float e, bool top_left) {
    if (e > 0.0f) {
        return true;
    }
    return e == 0.0f && top_left;
}

// 色を s 倍にする。0〜255 を超えないように、255 で止める
// Multiply each color channel by s, capped at 255.
Color scale_color(Color color, float s) {
    const float r = std::clamp(static_cast<float>(color.r) * s, 0.0f, 255.0f);
    const float g = std::clamp(static_cast<float>(color.g) * s, 0.0f, 255.0f);
    const float b = std::clamp(static_cast<float>(color.b) * s, 0.0f, 255.0f);

    // 0.5 を足してから切り捨てると、四捨五入になる
    // Adding 0.5 before truncating rounds the value.
    return Color{
        static_cast<uint8_t>(r + 0.5f),
        static_cast<uint8_t>(g + 0.5f),
        static_cast<uint8_t>(b + 0.5f),
    };
}

// Vec3 の x, y だけを取り出して、Vec2 にする
// Take only x and y from Vec3 and make a Vec2.
Vec2 to_vec2(Vec3 v) {
    return Vec2{v.x, v.y};
}

// 貼るための画像（テクスチャ）。#11 と同じ。texels は、上の行から順に、左から右へ並ぶ。(x, y) は texels[y * width + x]
// The texture to draw. Same as in Rasterizer #11. texels are stored from top row to bottom row, and left to right. (x, y) is texels[y * width + x].
struct Texture {
    int width = 0;
    int height = 0;
    std::vector<Color> texels;
};

// バイト列の offset 番目から、2バイトの整数を読む。#11 と同じ
// Read a 2-byte integer from a byte array at offset. Same as in Rasterizer #11.
int read_int16(const std::vector<uint8_t>& bytes, size_t offset) {
    return bytes[offset] | (bytes[offset + 1] << 8);
}

// バイト列の offset 番目から、4バイトの整数を読む。#11 と同じ
// Read a 4-byte integer from a byte array at offset. Same as in Rasterizer #11.
int read_int32(const std::vector<uint8_t>& bytes, size_t offset) {
    return bytes[offset] | (bytes[offset + 1] << 8) | (bytes[offset + 2] << 16) | (bytes[offset + 3] << 24);
}

// BMP ファイルを読んで、texture に入れる。読めたら true。読めるのは、24 ビットで圧縮なしのものだけ。#11 と同じ
// Read a BMP file into texture. Return true if it succeeds. Only uncompressed 24-bit files are supported. Same as in Rasterizer #11.
bool load_bmp(const char* path, Texture& texture) {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        std::printf("cannot open: %s\n", path);
        std::printf("run it from Visual Studio (F5), or set the working directory to the folder that has the image file\n");
        return false;
    }

    // ファイルの中身を、バイトの並びとして全部読む
    // Read the entire file as a sequence of bytes.
    file.seekg(0, std::ios::end);
    const int file_size = static_cast<int>(file.tellg());
    file.seekg(0, std::ios::beg);
    std::vector<uint8_t> bytes(file_size);
    file.read(reinterpret_cast<char*>(bytes.data()), file_size);

    if (file_size < 54 || bytes[0] != 'B' || bytes[1] != 'M') {
        std::printf("not a BMP file: %s\n", path);
        return false;
    }

    const int pixel_offset = read_int32(bytes, 10);
    const int header_size = read_int32(bytes, 14);
    const int width = read_int32(bytes, 18);
    const int height = read_int32(bytes, 22);
    const int bits = read_int16(bytes, 28);
    const int compression = read_int32(bytes, 30);

    if (header_size < 40) {
        std::printf("unsupported BMP header: %s\n", path);
        return false;
    }
    if (bits != 24) {
        std::printf("unsupported BMP: %d bits per pixel (only 24 bit is supported): %s\n", bits, path);
        std::printf("in Paint, save it as \"24-bit Bitmap\"\n");
        return false;
    }
    if (compression != 0) {
        std::printf("unsupported BMP: compressed (only uncompressed is supported): %s\n", path);
        return false;
    }
    if (height < 0) {
        std::printf("unsupported BMP: rows are stored from the top (negative height): %s\n", path);
        return false;
    }

    const int max_size = 4096;
    if (width <= 0 || height <= 0 || width > max_size || height > max_size) {
        std::printf("unsupported BMP size: %d x %d: %s\n", width, height, path);
        return false;
    }

    // 行の長さは、4バイトの倍数に切り上げる。足りない分が、行の終わりの詰め物
    // Round each row size up to a multiple of 4 bytes. The extra bytes are padding at the end of the row.
    const int row_bytes = (width * 3 + 3) / 4 * 4;
    if (pixel_offset < 54 || pixel_offset > file_size || row_bytes * height > file_size - pixel_offset) {
        std::printf("BMP file is too short: %s\n", path);
        return false;
    }

    texture.width = width;
    texture.height = height;
    texture.texels.assign(width * height, Color{0, 0, 0});
    for (int row = 0; row < height; row++) {
        // ファイルの最初の行が、画像の一番下。画像は上の行から並べるので、上下をひっくり返して入れる
        // The first row in the file is the bottom row of the image. Store rows from the top, so flip the image vertically as we read it.
        const int y = height - 1 - row;
        const int line_start = pixel_offset + row * row_bytes;
        for (int x = 0; x < width; x++) {
            const int i = line_start + x * 3;
            // ファイルの中は、青、緑、赤の順
            // Store file colors in blue, green, red order.
            texture.texels[y * width + x] = Color{bytes[i + 2], bytes[i + 1], bytes[i]};  
        }
    }

    std::printf("loaded: %s (%d x %d)\n", path, width, height);
    return true;
}

// 1色だけの 1×1 の画像を作る。UV を持たないモデルや、模様のない天井に貼ると、どこを取っても同じ色になる
// Make a 1x1 image with a single color. Every UV coordinate gets the same color when it is used on a model without UVs or on a plain ceiling.
Texture make_solid_texture(Color color) {
    Texture texture;
    texture.width = 1;
    texture.height = 1;
    texture.texels.push_back(color);
    return texture;
}

// 画像から、UV の位置の色を1つ取る。最近傍で、UV が 1 を超えたら繰り返す。#11 と同じ
// Get one color from the image at UV. Use nearest-neighbor sampling and repeat UV values above 1. Same as in Rasterizer #11.
Color sample_nearest(const Texture& texture, float u, float v) {
    const float wrapped_u = u - std::floor(u);
    const float wrapped_v = v - std::floor(v);
    const int x = std::clamp(static_cast<int>(wrapped_u * static_cast<float>(texture.width)), 0, texture.width - 1);
    const int y = std::clamp(static_cast<int>(wrapped_v * static_cast<float>(texture.height)), 0, texture.height - 1);
    return texture.texels[y * texture.width + x];
}

// 画面の上に置いた頂点。#11 と同じ。w で割ったあとの位置と、UV を混ぜるのに要る 1 / w、UV を持つ
// A vertex after it has been placed on screen. Same as in Rasterizer #11. It stores the position after dividing by w, 1 / w for interpolating UVs, and UV coordinates.
struct ScreenVertex {
    // x, y は画面のピクセルの位置。z は w で割ったあとの深度（0 が手前、1 が奥）
    // x and y are screen pixel positions. z is depth after dividing by w (0 is near, 1 is far).
    Vec3 position;  
    // 1 / w。w は、割る前の4つ目の値で、カメラからの奥行きと同じ
    // The value after dividing by w. Before division, w is the fourth component and is the same as camera depth.
    float inv_w;  
    Vec2 uv;  // x が u、y が v / x is u, and y is v.
};

// 度をラジアンに直す
// Convert degrees to radians.
float to_radians(float degrees) {
    return degrees * std::numbers::pi_v<float> / 180.0f;
}

// 4つの数の組。3D の点（x, y, z）に、4つ目の数 w を足したもの
// A group of four numbers. Add a fourth number w to a 3D point (x, y, z).
struct Vec4 {
    float x;
    float y;
    float z;
    float w;
};

// 4×4 の数の表。m[行][列]
// A 4x4 matrix of numbers. m[row][column]
struct Mat4 {
    float m[4][4];
};

// 行列 × 点。行列は左に書く（M * v）
// Matrix × point. Write the matrix on the left (M * v).
Vec4 operator*(const Mat4& a, Vec4 v) {
    const float in[4] = {v.x, v.y, v.z, v.w};
    float out[4] = {};
    for (int row = 0; row < 4; row++) {
        for (int col = 0; col < 4; col++) {
            out[row] += a.m[row][col] * in[col];
        }
    }
    return Vec4{out[0], out[1], out[2], out[3]};
}

// 行列 × 行列。右側の行列から順に効く
// Matrix times matrix. The right-hand matrix is applied first.
Mat4 operator*(const Mat4& a, const Mat4& b) {
    Mat4 r = {};
    for (int row = 0; row < 4; row++) {
        for (int col = 0; col < 4; col++) {
            for (int k = 0; k < 4; k++) {
                r.m[row][col] += a.m[row][k] * b.m[k][col];
            }
        }
    }
    return r;
}

// 何も動かさない行列
// The identity matrix.
Mat4 identity() {
    return Mat4{{
        {1.0f, 0.0f, 0.0f, 0.0f},
        {0.0f, 1.0f, 0.0f, 0.0f},
        {0.0f, 0.0f, 1.0f, 0.0f},
        {0.0f, 0.0f, 0.0f, 1.0f},
    }};
}

// 点を (x, y, z) だけ動かす行列
// A matrix that moves a point by (x, y, z).
Mat4 translate(float x, float y, float z) {
    Mat4 r = identity();
    r.m[0][3] = x;
    r.m[1][3] = y;
    r.m[2][3] = z;
    return r;
}

// 大きさを s 倍にする行列
// A matrix that scales by s.
Mat4 scale(float s) {
    Mat4 r = identity();
    r.m[0][0] = s;
    r.m[1][1] = s;
    r.m[2][2] = s;
    return r;
}

// y 軸のまわりに angle だけ回す行列。angle はラジアン。#07 と同じ
// Rotate around the y-axis by angle. angle is in radians. Same as in Rasterizer #07.
Mat4 rotate_y(float angle) {
    const float c = std::cos(angle);
    const float s = std::sin(angle);
    return Mat4{{
        {c, 0.0f, s, 0.0f},
        {0.0f, 1.0f, 0.0f, 0.0f},
        {-s, 0.0f, c, 0.0f},
        {0.0f, 0.0f, 0.0f, 1.0f},
    }};
}

// 透視投影の行列。#10 と同じ。fov_y は縦の視野角（ラジアン）、aspect は画面の横 ÷ 縦
// Perspective projection matrix. Same as in Rasterizer #10. fov_y is the vertical field of view in radians; aspect is screen width divided by height.
Mat4 perspective(float fov_y, float aspect, float near_z, float far_z) {
    const float f = 1.0f / std::tan(fov_y * 0.5f);

    Mat4 r = {};
    r.m[0][0] = f / aspect;
    r.m[1][1] = f;
    r.m[2][2] = far_z / (far_z - near_z);
    r.m[2][3] = -near_z * far_z / (far_z - near_z);
    r.m[3][2] = 1.0f;
    return r;
}

// 頂点。透視投影まで掛け終わった位置（w で割る前）と、UV を持つ。#11 と同じ
// A vertex with its position after perspective projection (before dividing by w) and its UV coordinates. Same as in Rasterizer #11.
struct Vertex {
    Vec4 position;
    Vec2 uv;  // x が u、y が v / x is u, and y is v.
};

// w で割ってから、画面のピクセルの位置と深度にする。#11 と同じ形
// カメラの後ろ（w が 0 以下）の点は、ここでは正しく扱えない。draw_mesh が、ニアより手前の頂点を使う三角形ごと捨てている
// Divide by w, then convert to screen pixel coordinates and depth. Same form as in Rasterizer #11.
// Points behind the camera (w <= 0) are not handled correctly here. draw_mesh discards triangles that use a vertex closer than the near plane.
ScreenVertex to_screen(const Canvas& canvas, const Vertex& vertex) {
    const Vec4 clip = vertex.position;

    // 割り算は遅い。1 / w を1回だけ求めて、x, y, z には掛け算で割ったことにする。頂点ごとの割り算は、この1回だけ
    // Division is slow. Compute 1 / w once and multiply x, y, and z by it instead. This is the only division per vertex.
    const float inv_w = 1.0f / clip.w;
    const float nx = clip.x * inv_w;
    const float ny = clip.y * inv_w;
    const float depth = clip.z * inv_w;

    // -1〜1 を、0〜画面の幅（高さ）のピクセルの位置にする。画面の y は下向きなので、y は上下をひっくり返す
    // Convert -1 to 1 into pixel positions from 0 to the screen width or height. Screen y points down, so flip y.
    const float sx = (nx + 1.0f) * 0.5f * static_cast<float>(canvas.width);
    const float sy = (1.0f - ny) * 0.5f * static_cast<float>(canvas.height);

    return ScreenVertex{Vec3{sx, sy, depth}, inv_w, vertex.uv};
}

// 頂点の画面の位置を、ピクセル単位の整数に丸める（当時の再現）。深度・1 / w・UV は、そのまま
// ピクセルの中心は +0.5 の位置にあるので、丸めた頂点は、ピクセルのマスの角にはまる
// 0.5 を足してから切り捨てると、四捨五入になる。画面の上で隣り合う三角形は、共有する頂点が同じ位置に丸められるので、隙間はできない
// Round vertex screen positions to integer pixel coordinates to recreate the old method. Keep depth, 1 / w, and UV unchanged.
// Pixel centers are at +0.5, so snapped vertices land on pixel corners.
// Adding 0.5 before truncating rounds to the nearest integer. Adjacent screen-space triangles round their shared vertex to the same position, so there are no gaps.
ScreenVertex snap_to_pixel(const ScreenVertex& vertex) {
    ScreenVertex r = vertex;
    r.position.x = std::floor(vertex.position.x + 0.5f);
    r.position.y = std::floor(vertex.position.y + 0.5f);
    return r;
}

// 三角形の集まり。#11 と同じ。頂点の位置の並びと、三角形の番号の並びを、別々に持つ
// A collection of triangles. Same as in Rasterizer #11. Store vertex positions and triangle indices in separate arrays.
struct Mesh {
    std::vector<Vec3> positions;  // 頂点の位置 / Vertex position.
    // 頂点ごとの UV。positions と同じ数。OBJ から読んだモデルは UV を持たないので、空のまま
    // UV coordinates for each vertex, with the same count as positions. Models loaded from OBJ have no UVs, so this stays empty.
    std::vector<Vec2> uvs;  
    // 3つで1つの三角形。positions の何番目の頂点を使うかの番号（0 から数える）
    // One triangle made from three vertex indices into positions (counting from 0).
    std::vector<int> indices;  
};

// OBJ ファイルを読んで、mesh に入れる。読めたら true。ここで使うのは、頂点の行 "v x y z" と、三角形の行 "f a b c" だけ
// Read an OBJ file into mesh. Return true if it succeeds. This reader only supports vertex lines "v x y z" and triangle lines "f a b c".
bool load_obj(const char* path, Mesh& mesh) {
    std::ifstream file(path);
    if (!file) {
        std::printf("cannot open: %s\n", path);
        std::printf("run it from Visual Studio (F5), or set the working directory to the folder that has the model file\n");
        return false;
    }

    int skipped_lines = 0;
    std::string line;
    while (std::getline(file, line)) {
        std::istringstream in(line);
        std::string head;
        in >> head;

        if (head == "v") {
            Vec3 p = {};
            in >> p.x >> p.y >> p.z;
            if (in.fail()) {
                skipped_lines++;
                continue;
            }
            mesh.positions.push_back(p);
        } else if (head == "f") {
            int a = 0;
            int b = 0;
            int c = 0;
            in >> a >> b >> c;

            // 番号を3つ読めなかった行と、4つ目がある行（四角形など）は、この読み方では扱えない
            // This reader cannot handle a line if it does not contain three indices or has a fourth index, such as a quad.
            std::string extra;
            if (in.fail() || (in >> extra)) {
                skipped_lines++;
                continue;
            }

            // OBJ の番号は 1 から始まる。配列の番号は 0 から
            // OBJ indices start at 1. Array indices start at 0.
            mesh.indices.push_back(a - 1);
            mesh.indices.push_back(b - 1);
            mesh.indices.push_back(c - 1);
        }
    }

    if (skipped_lines > 0) {
        std::printf("skipped lines: %d (only \"v x y z\" and \"f a b c\" are supported)\n", skipped_lines);
    }
    if (mesh.positions.empty() || mesh.indices.empty()) {
        std::printf("no triangles in: %s\n", path);
        return false;
    }

    std::printf("loaded: %s (%d vertices, %d triangles)\n", path, static_cast<int>(mesh.positions.size()), static_cast<int>(mesh.indices.size() / 3));
    return true;
}

// 三角形 a, b, c の法線。面に垂直で、長さが1の向き。#10 と同じ
// The normal of triangle a, b, c. It is a unit direction perpendicular to the face. Same as in Rasterizer #10.
Vec3 face_normal(Vec3 a, Vec3 b, Vec3 c) {
    return normalize(cross(b - a, c - a));
}

// 実験の場面。1 = 1m
// The test scene. 1 = 1 m.
const float fov_y_degrees = 50.0f;  // 縦の視野角。#11 と同じ / The vertical field of view. Same as in Rasterizer #11.
// #11 と同じ。カメラからこれより近いところは映さない
// Same as in Rasterizer #11. Do not draw anything closer than this to the camera.
const float camera_near = 0.1f;  
const float camera_far = 100.0f;
const float corridor_half_width = 2.0f;  // 廊下の幅の半分。幅は 4m / Half the hallway width. The full width is 4 m.
const float wall_height = 2.5f;  // 床から天井までの高さ / The height from the floor to the ceiling.
// 床・壁・天井は、廊下に沿って、この長さのタイルに区切る。床の1タイルは 4m × 2m の四角形（三角形2つ）
// Split the floor, walls, and ceiling into tiles of this length along the hallway. One floor tile is a 4 m by 2 m rectangle made of two triangles.
const float tile_length = 2.0f;  
// カメラの前、12 タイル（24m）ぶんを描く。それより先は、小さすぎて見えない。細かく分けると三角形が増えて重いので、描く範囲は狭めてある
// Draw 12 tiles (24 m) in front of the camera. Anything farther away is too small to see. Subdivision creates more triangles and takes longer, so keep the draw distance short.
const int tiles_ahead = 12;  
// 「近くだけ分ける」の、近くのタイルの数。4 タイルで 8m
// The number of nearby tiles for the "split nearby only" setting. Four tiles cover 8 m.
const int near_split_tiles = 4;  
// ティーポットは、8 タイル（16m）ごとに 1 個。三角形がとても多い（約 2500）ので、カメラの前の 8 タイルぶんだけ描く。いつも 1 個だけ見える
// Place one teapot every 8 tiles (16 m). It has many triangles (about 2500), so draw only the 8 tiles in front of the camera. Exactly one teapot is always visible.
const int teapot_period = 8;  
const float camera_height = 1.2f;  // カメラの高さ。目の高さ / Camera height, at eye level.
// カメラが前に進む速さ（m/秒）。ゆっくりなほど、丸めの揺れが目立つ
// The camera speed in meters per second. Slower movement makes snapping wobble easier to see.
const float camera_speed = 0.5f;  
// ポスターの、タイルの中での位置（タイルの手前の端から）と大きさ。看板の絵の縦横の比（82 : 62）に合わせてある
// The poster position within a tile, measured from its near edge, and its size. Match the aspect ratio of the sign picture (82:62).
const float poster_z = 0.3f;  
const float poster_width = 1.4f;
const float poster_bottom = 0.7f;
const float poster_top = 1.75f;
// ポスターを壁から浮かせる量。3cm あれば、深度の誤差で壁に負けない（番外編 Zファイティング）
// How far the poster floats off the wall. A 3 cm gap is enough to keep it from losing to the wall due to depth precision. See the extra episode on Z-fighting.
const float poster_lift = 0.03f;  
// ティーポットの大きさ。teapot.obj は高さが約 2.4 なので、0.35 倍で約 0.85m
// The teapot size. teapot.obj is about 2.4 units high, so a scale of 0.35 makes it about 0.85 m tall.
const float teapot_scale = 0.35f;  
const float teapot_spin_speed = 0.5f;  // ティーポットが回る速さ（1秒あたりのラジアン） / The teapot rotation speed in radians per second.

// 面から光へ向かう向き。右上の手前に光源がある。暗い廊下でも模様が見えるように、環境光を大きめにしてある
// The direction from a face toward the light. The light is above and to the right, in front of the camera. Use stronger ambient light so the pattern is visible in the dark hallway.
const Vec3 to_light = normalize(Vec3{0.3f, 1.0f, -0.4f});
const float ambient = 0.5f;

const Color background = from_hex(0x101030);
// V キーで、違うピクセルを光らせる色
// The color used to light up different pixels when V is pressed.
const Color highlight_color = from_hex(0xFFC000);  
// V キーで、色が違うとみなす差。RGB のどれかが、これより大きく違うとき。レンガの細かいムラ（差は 20 ほど）は、違いに数えない
// The color difference threshold for V. Treat a pixel as different if any RGB channel differs by more than this. Ignore small variations in the brick texture (about 20).
const int difference_threshold = 40;  

// 床・壁・ポスターの分け方の選べる値。1〜5 キーが、ここの何番目かに対応する。1枚の四角形を、n × n のマスに分ける
// Available subdivision choices for the floor, walls, and posters. Keys 1-5 select an entry here. Split each rectangle into an n by n grid.
const int split_count = 5;
const int split_choices[split_count] = {1, 2, 4, 8, 16};

// 歪みを数える面の種類。UV を持たないもの（天井、ティーポット）は数えない
// The face groups to measure for distortion. Do not count surfaces without UVs (the ceiling and teapot).
const int group_floor = 0;
const int group_wall = 1;
const int group_poster = 2;
const int group_count = 3;
const char* const group_names[group_count] = {"floor", "walls", "posters"};

// キーで切り替える設定。毎フレーム、これを見て描き方を変える
// Settings changed by keys. Check them every frame to choose how to draw.
struct Settings {
    // true なら、UV を w で割って混ぜて、割り戻す（#11）。false なら、UV をそのまま混ぜる（アフィン）
    // If true, divide UV by w, interpolate, then divide back by 1 / w (Rasterizer #11). If false, interpolate UV directly (affine interpolation).
    bool perspective_correct;  
    bool snap_vertices;  // true なら、頂点の画面の位置を、ピクセルの整数に丸める / If true, round vertex screen positions to integer pixels.
    // 床・壁・ポスターの分け方。split_choices の何番目か
    // Which entry in split_choices selects the floor, wall, and poster subdivision.
    int split_index;  
    // true なら、カメラに近い near_split_tiles 個のタイルだけを分けて、先のタイルは 1×1 のまま（当時の工夫）
    // If true, subdivide only the near_split_tiles tiles closest to the camera. Keep farther tiles at 1x1, as in the old method.
    bool split_near_only;  
    // true なら、透視補正あり・なしの UV の差を数える。絵には影響しない
    // If true, measure the UV difference with and without perspective-correct interpolation. This does not affect the image.
    bool measure_uv;  
};

// 透視補正あり・なしの UV の差（テクセル単位）の記録。ピクセルごとの差を足していく
// Per-pixel record of the UV difference with and without perspective-correct interpolation, in texels.
struct UvError {
    long long pixels;  // 数えたピクセル / Number of pixels measured.
    double sum;  // 差の合計。平均は sum / pixels / Total difference. The average is sum / pixels.
    float max;  // 一番大きな差 / Largest difference.
    // 差が 1 テクセル以上のピクセル（1 テクセルずれると、別の色のマスを取る）
    // Pixels with a difference of at least 1 texel. A shift of one texel samples a different color cell.
    long long over_one;  
    long long over_four;  // 差が 4 テクセル以上のピクセル / Pixels with a difference of at least 4 texels.
};

// 1フレームで、何をどれだけしたかの記録
// Record of how much work was done in one frame.
struct Stats {
    long long triangles;  // 塗った三角形（画面の上で表を向いているもの） / Triangles drawn (those facing forward on screen).
    // そのうち、床・壁・ポスターの三角形（面の種類ごと）
    // Among them, floor, wall, and poster triangles, counted by face group.
    long long group_triangles[group_count];  
    long long pixels;  // 色を塗ったピクセル / Pixels that received a color.
    long long pixel_divides;  // ピクセルごとの割り算（1 / w） / Per-pixel division (1 / w).
    long long triangle_divides;  // 三角形ごとの割り算（1 / 面積） / Per-triangle division (1 / area).
    long long vertex_divides;  // 頂点ごとの割り算（1 / w） / Per-vertex division (1 / w).
    long long snapped_vertices;  // 丸めた頂点 / Vertices snapped to integer pixel positions.
    double snap_sum;  // 丸めで動いた距離（ピクセル）の合計 / Total distance moved by snapping, in pixels.
    float snap_max;  // 一番大きく動いた距離 / Largest distance moved.
    UvError uv_error[group_count];
};

// 1フレームぶんの記録。深度バッファは canvas.pixels と同じ並び
// Per-frame data. The depth buffer uses the same order as canvas.pixels.
struct Frame {
    std::vector<float> depth_buffer;
    Stats stats;
};

// ピクセル1つの UV の差 error（テクセル単位）を、記録に足す
// Add the UV difference error for one pixel (in texels) to the record.
void record_uv_error(UvError& uv_error, float error) {
    uv_error.pixels++;
    uv_error.sum += static_cast<double>(error);
    uv_error.max = std::max(uv_error.max, error);
    if (error >= 1.0f) {
        uv_error.over_one++;
    }
    if (error >= 4.0f) {
        uv_error.over_four++;
    }
}

// 記録 part を、total に足す
// Add record part to total.
void add_uv_error(UvError& total, const UvError& part) {
    total.pixels += part.pixels;
    total.sum += part.sum;
    total.max = std::max(total.max, part.max);
    total.over_one += part.over_one;
    total.over_four += part.over_four;
}

// UV を、重心座標 b0, b1, b2 でそのまま混ぜる（透視補正なし。アフィン）
// 画面の上でまっすぐ混ぜるので、割り算がない。でも、斜めの面では、混ぜる割合が実際の奥行きとずれて、模様が歪む
// Interpolate UV directly with barycentric coordinates b0, b1, and b2 (without perspective-correct interpolation; affine interpolation).
// The values are interpolated linearly on screen, so no division is needed. On a slanted face, though, the interpolation weights do not match the actual depth, which distorts the pattern.
Vec2 mix_uv_affine(const ScreenVertex& a, const ScreenVertex& b, const ScreenVertex& c, float b0, float b1, float b2) {
    return Vec2{
        b0 * a.uv.x + b1 * b.uv.x + b2 * c.uv.x,
        b0 * a.uv.y + b1 * b.uv.y + b2 * c.uv.y,
    };
}

// UV を、透視補正をして混ぜる。#11 と同じ
// 画面の上でまっすぐ（一次式で）変わるのは、w で割った値。u / w、v / w、1 / w を混ぜて、最後に w で割り戻す
// Interpolate UV with perspective-correct interpolation. Same as in Rasterizer #11.
// The values that change linearly on screen are the values divided by w. Interpolate u / w, v / w, and 1 / w, then divide by the interpolated 1 / w at the end.
Vec2 mix_uv_perspective(const ScreenVertex& a, const ScreenVertex& b, const ScreenVertex& c, float b0, float b1, float b2) {
    const float inv_w = b0 * a.inv_w + b1 * b.inv_w + b2 * c.inv_w;
    const float u_over_w = b0 * (a.uv.x * a.inv_w) + b1 * (b.uv.x * b.inv_w) + b2 * (c.uv.x * c.inv_w);
    const float v_over_w = b0 * (a.uv.y * a.inv_w) + b1 * (b.uv.y * b.inv_w) + b2 * (c.uv.y * c.inv_w);

    // ピクセルごとの割り算は、この1回だけ。w を1回だけ求めて、u と v には掛け算で戻す
    // Do the per-pixel division only once. Compute 1 / w once, then multiply u and v by it.
    const float w = 1.0f / inv_w;
    return Vec2{u_over_w * w, v_over_w * w};
}

// a, b, c を頂点とする三角形の中を、画像で塗る。#11 の fill_triangle に、設定（settings）と数える記録（frame.stats）を足したもの
// 頂点は、画面の上の位置（ピクセル）と深度、1 / w、UV を持つ。画面の上で時計回りに並べる
// group は、歪みを数えるときの面の種類（group_floor など）。負なら数えない
// Fill the inside of triangle a, b, c with an image. This extends the Rasterizer #11 fill_triangle with settings and measurement data (frame.stats).
// Each vertex stores its screen position in pixels, depth, 1 / w, and UV. List vertices clockwise on screen.
// group is the face group used to measure distortion (such as group_floor). Do not count a negative group.
void fill_triangle(Canvas& canvas, Frame& frame, const Settings& settings, const ScreenVertex& a, const ScreenVertex& b, const ScreenVertex& c, const Texture& texture, float light, int group) {
    const Vec2 a_xy = to_vec2(a.position);
    const Vec2 b_xy = to_vec2(b.position);
    const Vec2 c_xy = to_vec2(c.position);

    // 三角形全体の面積の2倍。0 以下のときは、塗らずに終わる。頂点を丸めると、細い三角形が潰れて、0 になることがある
    // Twice the triangle area. If it is 0 or less, stop without drawing. Snapping can collapse a thin triangle to zero area.
    const float area = edge_function(a_xy, b_xy, c_xy);
    if (area <= 0.0f) {
        return;
    }

    // 面積で割る割り算は、三角形ごとに1回だけして、ピクセルごとには掛け算にする。#11 では、ピクセルごとに e0 / area と割っていた
    // Divide by area once per triangle, then multiply for each pixel. In Rasterizer #11, e0 was divided by area for every pixel.
    const float inv_area = 1.0f / area;
    frame.stats.triangles++;
    frame.stats.triangle_divides++;
    if (group >= 0) {
        frame.stats.group_triangles[group]++;
    }

    // 三角形をぎりぎり囲む四角形を求めて、画面の中に切り詰める。#11 と同じ
    // Find the smallest rectangle around a triangle and clip it to the screen. Same as in Rasterizer #11.
    const float last_x = static_cast<float>(canvas.width - 1);
    const float last_y = static_cast<float>(canvas.height - 1);
    const float box_min_x = std::clamp(std::min(a_xy.x, std::min(b_xy.x, c_xy.x)), 0.0f, last_x);
    const float box_max_x = std::clamp(std::max(a_xy.x, std::max(b_xy.x, c_xy.x)), 0.0f, last_x);
    const float box_min_y = std::clamp(std::min(a_xy.y, std::min(b_xy.y, c_xy.y)), 0.0f, last_y);
    const float box_max_y = std::clamp(std::max(a_xy.y, std::max(b_xy.y, c_xy.y)), 0.0f, last_y);

    const int min_x = static_cast<int>(std::floor(box_min_x));
    const int max_x = static_cast<int>(std::ceil(box_max_x));
    const int min_y = static_cast<int>(std::floor(box_min_y));
    const int max_y = static_cast<int>(std::ceil(box_max_y));

    // 3本の辺が、上の辺か左の辺か。三角形ごとに1回決めれば足りる
    // Whether each of the three edges is a top or left edge. Decide once per triangle.
    const bool top_left0 = is_top_left(b_xy, c_xy);
    const bool top_left1 = is_top_left(c_xy, a_xy);
    const bool top_left2 = is_top_left(a_xy, b_xy);

    for (int y = min_y; y <= max_y; y++) {
        for (int x = min_x; x <= max_x; x++) {
            const Vec2 p = {static_cast<float>(x) + 0.5f, static_cast<float>(y) + 0.5f};

            const float e0 = edge_function(b_xy, c_xy, p);
            const float e1 = edge_function(c_xy, a_xy, p);
            const float e2 = edge_function(a_xy, b_xy, p);

            if (covers(e0, top_left0) && covers(e1, top_left1) && covers(e2, top_left2)) {
                // 重心座標。辺の値に 1 / 面積を掛けると、合計がちょうど 1 になる3つの数になる
                // Barycentric coordinates. Multiply each edge value by 1 / area to get three numbers that add up to 1.
                const float b0 = e0 * inv_area;
                const float b1 = e1 * inv_area;
                const float b2 = e2 * inv_area;

                // 深度は、w で割ったあとの値なので、そのまま混ぜてよい
                // Depth is already divided by w, so it can be interpolated directly.
                const float depth = b0 * a.position.z + b1 * b.position.z + b2 * c.position.z;

                // 今までに塗ったものより手前のときだけ、色を塗る
                // Write a color only when the value is closer than anything drawn so far.
                const int index = y * canvas.width + x;
                if (depth < frame.depth_buffer[index]) {
                    frame.depth_buffer[index] = depth;

                    // UV の混ぜ方が、この実験の主役。透視補正ありは、ピクセルごとに割り算が1回要る。なしは、要らない
                    // UV interpolation is the focus of this experiment. Perspective-correct interpolation needs one division per pixel; affine interpolation does not.
                    Vec2 uv = {};
                    if (settings.perspective_correct) {
                        uv = mix_uv_perspective(a, b, c, b0, b1, b2);
                        frame.stats.pixel_divides++;
                    } else {
                        uv = mix_uv_affine(a, b, c, b0, b1, b2);
                    }

                    // 数えるときは、もう一方の混ぜ方でも UV を求めて、2つの UV の差を記録する。絵には使わない
                    // UV の差に画像の幅と高さを掛けると、画像のマス（テクセル）で何個ぶんずれているかになる
                    // While measuring, also calculate UV with the other interpolation method and record the difference. Do not use it for the image.
                    // Multiply the UV difference by the image width and height to get the shift in texels.
                    if (settings.measure_uv && group >= 0) {
                        const Vec2 affine = mix_uv_affine(a, b, c, b0, b1, b2);
                        const Vec2 correct = mix_uv_perspective(a, b, c, b0, b1, b2);
                        const float du = (affine.x - correct.x) * static_cast<float>(texture.width);
                        const float dv = (affine.y - correct.y) * static_cast<float>(texture.height);
                        record_uv_error(frame.stats.uv_error[group], std::sqrt(du * du + dv * dv));
                    }

                    set_pixel(canvas, x, y, scale_color(sample_nearest(texture, uv.x, uv.y), light));
                    frame.stats.pixels++;
                }
            }
        }
    }
}

// mesh の三角形を、1つずつ塗る。裏を向いた三角形は、塗らずに捨てる。#11 の draw_mesh に、設定と記録を足したもの
// model は、メッシュを世界の中に置く行列。view_projection は、世界を画面に映す行列
// settings.snap_vertices が true なら、頂点を画面の位置にしたあとで、ピクセルの整数に丸める
// Draw each triangle in mesh. Discard back-facing triangles. This extends the Rasterizer #11 draw_mesh with settings and measurement data.
// model places the mesh in world space. view_projection projects the world onto the screen.
// If settings.snap_vertices is true, round each vertex to an integer pixel position after converting it to screen coordinates.
void draw_mesh(Canvas& canvas, Frame& frame, const Settings& settings, const Mesh& mesh, const Mat4& model, const Mat4& view_projection, const Texture& texture, int group) {
    const int vertex_count = static_cast<int>(mesh.positions.size());

    // UV が頂点と同じ数だけあるときだけ、使う
    // Use the UVs only when there is one for each vertex.
    const bool has_uv = static_cast<int>(mesh.uvs.size()) == vertex_count;

    // 頂点を先に全部、世界の中の位置と、画面の位置・深度・1 / w にする
    // Convert all vertices to world positions and then to screen positions, depth, and 1 / w.
    std::vector<Vec3> world;
    std::vector<ScreenVertex> screen;
    std::vector<bool> is_usable;
    world.reserve(mesh.positions.size());
    screen.reserve(mesh.positions.size());
    is_usable.reserve(mesh.positions.size());
    for (int i = 0; i < vertex_count; i++) {
        const Vec3 p = mesh.positions[i];
        const Vec4 placed = model * Vec4{p.x, p.y, p.z, 1.0f};
        world.push_back(Vec3{placed.x, placed.y, placed.z});

        const Vertex vertex = {view_projection * placed, has_uv ? mesh.uvs[i] : Vec2{0.0f, 0.0f}};

        // ニアより手前の頂点は、ここでは正しく扱えない。その頂点を使う三角形は、描かずに捨てる（ニアで切る方法は #12 で作る）
        // この場面は、カメラのすぐ前が画面の外になるように作ってあるので、捨てても穴は見えない
        // Vertices closer than the near plane are not handled correctly here. Skip any triangle that uses one (clipping at the near plane is added in #12).
        // In this scene, the area just in front of the camera is outside the screen, so skipping these triangles leaves no visible holes.
        if (vertex.position.w < camera_near) {
            is_usable.push_back(false);
            screen.push_back(ScreenVertex{});
            continue;
        }
        is_usable.push_back(true);

        ScreenVertex s = to_screen(canvas, vertex);
        frame.stats.vertex_divides++;

        if (settings.snap_vertices) {
            // 丸める前と後で、頂点がどれだけ動いたかも、記録しておく
            // Also record how far each vertex moved before and after snapping.
            const ScreenVertex snapped = snap_to_pixel(s);
            const float dx = snapped.position.x - s.position.x;
            const float dy = snapped.position.y - s.position.y;
            const float moved = std::sqrt(dx * dx + dy * dy);
            frame.stats.snapped_vertices++;
            frame.stats.snap_sum += static_cast<double>(moved);
            frame.stats.snap_max = std::max(frame.stats.snap_max, moved);
            s = snapped;
        }
        screen.push_back(s);
    }

    const int triangle_count = static_cast<int>(mesh.indices.size() / 3);
    for (int i = 0; i < triangle_count; i++) {
        const int ia = mesh.indices[i * 3];
        const int ib = mesh.indices[i * 3 + 1];
        const int ic = mesh.indices[i * 3 + 2];

        // ファイルは外から来るものなので、壊れているかもしれない。番号が頂点の外を指していたら、その三角形は飛ばす
        // Files come from outside the program and may be malformed. Skip a triangle if an index points outside the vertex array.
        if (ia < 0 || ia >= vertex_count || ib < 0 || ib >= vertex_count || ic < 0 || ic >= vertex_count) {
            continue;
        }
        if (!is_usable[ia] || !is_usable[ib] || !is_usable[ic]) {
            continue;
        }

        const ScreenVertex& a = screen[ia];
        const ScreenVertex& b = screen[ib];
        const ScreenVertex& c = screen[ic];

        // 画面の上で反時計回りなら、裏を向いている。塗る前に、ここで捨てる（背面カリング）
        // If a triangle is counterclockwise on screen, it faces backward. Skip it here before filling (back-face culling).
        if (edge_function(to_vec2(a.position), to_vec2(b.position), to_vec2(c.position)) <= 0.0f) {
            continue;
        }

        // 面の明るさ。#10 と同じ（ランバートの式と環境光）。法線は、世界の中の位置から求める
        // Face brightness. Same as in Rasterizer #10: Lambert shading and ambient light. Find the normal from the world-space position.
        const Vec3 normal = face_normal(world[ia], world[ib], world[ic]);
        const float diffuse = std::max(0.0f, dot(normal, to_light));
        const float light = ambient + (1.0f - ambient) * diffuse;

        fill_triangle(canvas, frame, settings, a, b, c, texture, light, group);
    }
}

// 四角形を、n × n のマスに分けて、mesh に足す。1マスは三角形2つ
// 四角形は、表から見て時計回りに並べた長方形 a, b, c, d。a → b が1つめの方向、a → d が2つめの方向。4つ目の角 c は、a, b, d から決まるので、渡さない
// 位置も UV も、角から角へ、まっすぐ（一次式で）変える。UV は、頂点ごとに持つので、分けた頂点にも UV が付く
// 分けても、世界の中の形は変わらない。変わるのは、画面の上で UV を混ぜる範囲だけ。小さな三角形ほど、混ぜる範囲が狭くて、透視補正をしなくても歪みが小さい
// Split a rectangle into an n by n grid and add it to mesh. Each grid cell uses two triangles.
// The rectangle corners a, b, c, d are ordered clockwise as seen from the front. a → b is the first direction, and a → d is the second. Do not pass corner c because it is determined by a, b, and d.
// Interpolate positions and UVs linearly from corner to corner. Each vertex has UVs, so the new vertices also get UVs.
// Subdivision does not change the shape in world space. It only narrows the screen-space area used to interpolate UVs. Smaller triangles use a smaller interpolation area, so they have less distortion without perspective-correct interpolation.
void add_grid(Mesh& mesh, Vec3 a, Vec3 b, Vec3 d, Vec2 uv_a, Vec2 uv_b, Vec2 uv_d, int n) {
    const int first = static_cast<int>(mesh.positions.size());
    for (int j = 0; j <= n; j++) {
        for (int i = 0; i <= n; i++) {
            // a → d 方向の割合
            // Fraction along the a → d direction.
            const float s = static_cast<float>(i) / static_cast<float>(n);  
            // a → b 方向の割合
            // Fraction along the a → b direction.
            const float t = static_cast<float>(j) / static_cast<float>(n);  
            mesh.positions.push_back(a + (d - a) * s + (b - a) * t);
            mesh.uvs.push_back(Vec2{
                uv_a.x + (uv_d.x - uv_a.x) * s + (uv_b.x - uv_a.x) * t,
                uv_a.y + (uv_d.y - uv_a.y) * s + (uv_b.y - uv_a.y) * t,
            });
        }
    }

    for (int j = 0; j < n; j++) {
        for (int i = 0; i < n; i++) {
            const int p00 = first + j * (n + 1) + i;  // a に近い角 / Corner near a.
            const int p10 = p00 + 1;  // d のほうへ1マス / One grid cell toward d.
            const int p01 = p00 + (n + 1);  // b のほうへ1マス / One grid cell toward b.
            const int p11 = p01 + 1;  // c に近い角 / Corner near c.

            // 四角形 a, b, c, d を、a と c をつなぐ対角線で、三角形2つに分ける。全部のマスで、対角線の向きをそろえる
            // Split quad a, b, c, d into two triangles along diagonal a to c. Keep the diagonal direction the same in every cell.
            mesh.indices.push_back(p00);
            mesh.indices.push_back(p01);
            mesh.indices.push_back(p11);
            mesh.indices.push_back(p00);
            mesh.indices.push_back(p11);
            mesh.indices.push_back(p10);
        }
    }
}

// 廊下の1タイルぶんの部品。タイルは、手前の端が z = 0 で、奥へ tile_length だけ続く。廊下の中心が x = 0、床が y = 0
// 同じ部品を、タイルごとに動かして並べる（draw_scene）
// One hallway tile. Its near edge is at z = 0 and it extends tile_length toward the far end. The hallway center is at x = 0 and the floor is at y = 0.
// Move and place copies of this tile along the hallway in draw_scene.
struct Corridor {
    Mesh floor;
    // レンガの画像1枚が壁の 4m ぶん。タイルは 2m なので、画像の左半分と右半分を、交互に使う
    // One brick image covers 4 m of wall. Each tile is 2 m long, so alternate between the left and right halves of the image.
    Mesh left_wall[2];  
    Mesh right_wall[2];
    Mesh ceiling;
    Mesh left_poster;
    Mesh right_poster;
};

// 床・壁・ポスターを n × n に分けた、廊下の部品を作る。天井は模様がないので、分けない
// 床の UV は、タイル 4m × 2m に、画像1枚（128 × 64）。#11 と同じ大きさ（画像1枚が世界の 4 × 2）
// 壁の UV は、床と同じ大きさのレンガになるようにして、一番下のレンガの段が床にそろうようにした
// Build a hallway tile with the floor, walls, and posters split into an n by n grid. Do not split the plain ceiling.
// The floor UVs cover one image (128 by 64) over a 4 m by 2 m tile, same size as in Rasterizer #11 (one image covers 4 by 2 units in the world).
// Set the wall UVs so the bricks have the same size as on the floor and the bottom brick row lines up with the floor.
Corridor build_corridor(int n) {
    Corridor corridor = {};

    const float h = corridor_half_width;
    const float len = tile_length;
    const float height = wall_height;

    // 床。上から見て時計回りに並べる（手前・左、奥・左、奥・右、手前・右）
    // Floor. Order corners clockwise as seen from above: near left, far left, far right, near right.
    add_grid(corridor.floor, Vec3{-h, 0.0f, 0.0f}, Vec3{-h, 0.0f, len}, Vec3{h, 0.0f, 0.0f},
             Vec2{0.0f, 0.0f}, Vec2{0.0f, 1.0f}, Vec2{1.0f, 0.0f}, n);

    // 壁。廊下の中から見て時計回りに並べる（下・手前、上・手前、上・奥、下・奥）。左の壁は +x を向き、右の壁は -x を向く
    // v は、一番下で 1、上へ行くほど小さくなる。2m で画像1枚ぶん変わる
    // Wall. Order corners clockwise as seen from inside the hallway (bottom near, top near, top far, bottom far). The left wall faces +x and the right wall faces -x.
    // v is 1 at the bottom and decreases toward the top. One image covers 2 m of height.
    const float v_bottom = 1.0f;
    const float v_top = 1.0f - height / 2.0f;
    for (int half = 0; half < 2; half++) {
        const float u0 = 0.5f * static_cast<float>(half);
        const float u1 = u0 + 0.5f;
        add_grid(corridor.left_wall[half], Vec3{-h, 0.0f, 0.0f}, Vec3{-h, height, 0.0f}, Vec3{-h, 0.0f, len},
                 Vec2{u0, v_bottom}, Vec2{u0, v_top}, Vec2{u1, v_bottom}, n);

        // 右の壁は、廊下の中から見ると、奥が左になる。画像は左右が逆さになるが、レンガの模様なので、気にならない
        // From inside the hallway, the far end of the right wall is on the left. The image is flipped horizontally, but the brick pattern makes this hard to notice.
        add_grid(corridor.right_wall[half], Vec3{h, 0.0f, len}, Vec3{h, height, len}, Vec3{h, 0.0f, 0.0f},
                 Vec2{u1, v_bottom}, Vec2{u1, v_top}, Vec2{u0, v_bottom}, n);
    }

    // 天井。下から見て時計回りに並べる（手前・左、手前・右、奥・右、奥・左）。1マスのまま
    // Ceiling. Order corners clockwise as seen from below (near left, near right, far right, far left). Keep it as one grid cell.
    add_grid(corridor.ceiling, Vec3{-h, height, 0.0f}, Vec3{h, height, 0.0f}, Vec3{-h, height, len},
             Vec2{0.0f, 0.0f}, Vec2{0.0f, 0.0f}, Vec2{0.0f, 0.0f}, 1);

    // ポスター。壁から poster_lift だけ手前（廊下の中）に浮かせる。看板の絵は、画像の左上が、ポスターの左上
    // Poster. Float it poster_lift in front of the wall, inside the hallway. Place the image top-left at the poster top-left.
    const float lx = -h + poster_lift;
    const float rx = h - poster_lift;
    const float z0 = poster_z;
    const float z1 = poster_z + poster_width;
    add_grid(corridor.left_poster, Vec3{lx, poster_bottom, z0}, Vec3{lx, poster_top, z0}, Vec3{lx, poster_bottom, z1},
             Vec2{0.0f, 1.0f}, Vec2{0.0f, 0.0f}, Vec2{1.0f, 1.0f}, n);
    add_grid(corridor.right_poster, Vec3{rx, poster_bottom, z1}, Vec3{rx, poster_top, z1}, Vec3{rx, poster_bottom, z0},
             Vec2{0.0f, 1.0f}, Vec2{0.0f, 0.0f}, Vec2{1.0f, 1.0f}, n);

    return corridor;
}

// 場面に使う画像とモデル。ファイルから読んだものと、作ったもの
// Images and models used in the scene, both loaded from files and created here.
struct Assets {
    Texture brick;
    Texture doodle;
    Texture ceiling;
    Texture teapot_texture;
    Mesh teapot;
};

// カメラの位置 camera_z から見た、世界を画面に映す行列。カメラは、廊下の真ん中を、まっすぐ奥（+Z）へ向かって進む
// カメラを動かす代わりに、世界のほうを逆向きに動かす
// The matrix that projects the world onto the screen from camera position camera_z. The camera moves straight ahead along +Z through the center of the hallway.
// Move the world in the opposite direction instead of moving the camera.
Mat4 make_view_projection(const Canvas& canvas, float camera_z) {
    const float aspect = static_cast<float>(canvas.width) / static_cast<float>(canvas.height);
    const Mat4 projection = perspective(to_radians(fov_y_degrees), aspect, camera_near, camera_far);
    const Mat4 view = translate(0.0f, -camera_height, -camera_z);
    return projection * view;
}

// 1フレームぶんの絵を、canvas.pixels に描く。camera_z は、カメラの z の位置。scene_time は、ティーポットを回す時間
// 廊下は、4 タイル（8m）ごとに同じ眺めになる。タイル k は、手前の端が z = k * tile_length
//   k を 4 で割った余りが 0 … 左の壁にポスター、2 … 右の壁にポスター
//   k を 8 で割った余りが 3 … ティーポット（16m ごとに 1 個。右と左の交互）。カメラの前の 8 タイルぶんしか描かないので、描くのは必ず 1 個
// 手前のタイルから順に描く。奥のものは、深度テストで捨てられるので、色を計算する無駄が減る
// カメラのいるタイルは、頂点がニアより手前にあるので、描かれない（draw_mesh）
// Draw one frame into canvas.pixels. camera_z is the camera z position. scene_time is the teapot rotation time.
// The hallway view repeats every 4 tiles (8 m). Tile k starts at z = k * tile_length.
// If k modulo 4 is 0, put a poster on the left wall; if it is 2, put one on the right wall.
// If k modulo 8 is 3, put a teapot (one every 16 m, alternating sides). Only the 8 tiles in front of the camera are drawn, so exactly one teapot is drawn.
// Draw tiles from near to far. The depth test discards distant surfaces, which avoids calculating colors for them.
// The tile containing the camera is not drawn because its vertices are closer than the near plane (draw_mesh).
void render_scene(Canvas& canvas, Frame& frame, const Settings& settings, const std::vector<Corridor>& corridors, const Assets& assets, float camera_z, float scene_time) {
    std::fill(canvas.pixels.begin(), canvas.pixels.end(), background);
    std::fill(frame.depth_buffer.begin(), frame.depth_buffer.end(), 1.0f);
    frame.stats = Stats{};

    const Mat4 view_projection = make_view_projection(canvas, camera_z);
    const int first_tile = static_cast<int>(std::floor(camera_z / tile_length));
    for (int k = first_tile; k <= first_tile + tiles_ahead; k++) {
        const float z0 = static_cast<float>(k) * tile_length;
        const Mat4 tile = translate(0.0f, 0.0f, z0);
        const int phase = k % 4;

        // 「近くだけ分ける」のときは、カメラから遠いタイルを 1×1 の部品で描く。遠くは、模様が小さくて歪みが目立たない
        // With "split nearby only", draw distant tiles as 1x1 parts. Their patterns look small, so distortion is less visible.
        const bool is_near = (k - first_tile) <= near_split_tiles;
        const int split_index = (is_near || !settings.split_near_only) ? settings.split_index : 0;
        const Corridor& corridor = corridors[split_index];

        // ポスターとティーポットは、壁や床の手前にある。先に描くと、うしろに隠れるピクセルの分の仕事が減る
        // Posters and teapots are in front of walls and floors. Drawing them first avoids work on pixels that will be covered later.
        if (phase == 0) {
            draw_mesh(canvas, frame, settings, corridor.left_poster, tile, view_projection, assets.doodle, group_poster);
        }
        if (phase == 2) {
            draw_mesh(canvas, frame, settings, corridor.right_poster, tile, view_projection, assets.doodle, group_poster);
        }
        if (k % teapot_period == 3 && k - first_tile < teapot_period) {
            // ティーポットは、廊下の端に寄せて置く。カメラは真ん中を通るので、ぶつからない。置く側は、1個ごとに右と左を入れ替える
            // 動きは、右から順に、大きさを変える、その場で回す、タイルの上の場所へ動かす
            // Place the teapot near one end of the hallway, away from the camera path through the center. Alternate between the left and right sides for each teapot.
            // Apply transforms in this order: scale, rotate in place, then move to a position on the tile.
            const float side = ((k / teapot_period) % 2 == 0) ? 1.0f : -1.0f;
            const float angle = scene_time * teapot_spin_speed + static_cast<float>(k);
            const Mat4 teapot_model = translate(side * 1.1f, 0.0f, z0 + 1.0f) * rotate_y(angle) * scale(teapot_scale);
            draw_mesh(canvas, frame, settings, assets.teapot, teapot_model, view_projection, assets.teapot_texture, -1);
        }

        draw_mesh(canvas, frame, settings, corridor.floor, tile, view_projection, assets.brick, group_floor);
        draw_mesh(canvas, frame, settings, corridor.left_wall[k % 2], tile, view_projection, assets.brick, group_wall);
        draw_mesh(canvas, frame, settings, corridor.right_wall[k % 2], tile, view_projection, assets.brick, group_wall);
        draw_mesh(canvas, frame, settings, corridor.ceiling, tile, view_projection, assets.ceiling, -1);
    }
}

// 今の絵（current）と、canvas.pixels に入っている「全部戻した絵」を比べて、はっきり違うピクセルを光らせる
// 色の差が difference_threshold 以下のピクセルは、全部戻した絵を暗くして残す。どこが歪んで、どこが動いたかが見える
// 模様がずれたところと、輪郭が1ピクセルずれたところが光る。違ったピクセルの数を返す
// Compare the current image with the fully restored image stored in canvas.pixels, and light up pixels that differ clearly.
// For pixels whose color difference is at or below difference_threshold, keep the fully restored image but darken it. This shows where the pattern is distorted and where it moves.
// Light up places where the pattern shifts and where an edge moves by one pixel. Return the number of different pixels.
int draw_difference(Canvas& canvas, const std::vector<Color>& current) {
    int different = 0;
    for (size_t i = 0; i < current.size(); i++) {
        const Color reference = canvas.pixels[i];
        const int dr = std::abs(static_cast<int>(current[i].r) - static_cast<int>(reference.r));
        const int dg = std::abs(static_cast<int>(current[i].g) - static_cast<int>(reference.g));
        const int db = std::abs(static_cast<int>(current[i].b) - static_cast<int>(reference.b));
        if (std::max(dr, std::max(dg, db)) > difference_threshold) {
            canvas.pixels[i] = highlight_color;
            different++;
        } else {
            canvas.pixels[i] = scale_color(reference, 0.4f);
        }
    }
    return different;
}

// 今の設定を、コンソールに出す
// Print the current settings to the console.
void print_settings(const Settings& settings) {
    const int n = split_choices[settings.split_index];
    std::printf("perspective correction: %s   snap vertices to pixels: %s   split floor, walls and posters: %d x %d%s\n",
                settings.perspective_correct ? "on" : "off (affine)", settings.snap_vertices ? "on" : "off", n, n, settings.split_near_only ? " (only the nearest tiles)" : "");
}

// 1フレームで数えた数を、コンソールに出す。割り算の回数も出す
// Print the counts for one frame to the console, including the number of divisions.
void print_stats(const Settings& settings, const Stats& stats) {
    std::printf("  last frame: %lld triangles drawn, %lld pixels shaded\n", stats.triangles, stats.pixels);
    std::printf("  divisions: %lld per pixel (1 / w), %lld per triangle (1 / area), %lld per vertex (1 / w)\n", stats.pixel_divides, stats.triangle_divides, stats.vertex_divides);
    if (settings.snap_vertices && stats.snapped_vertices > 0) {
        std::printf("  snapping moved %lld vertices by %.3f pixels on average, %.3f at most\n", stats.snapped_vertices, stats.snap_sum / static_cast<double>(stats.snapped_vertices), static_cast<double>(stats.snap_max));
    }
}

// 追いかけている頂点の、画面の位置を出す。丸める前の位置と、丸めたあとの位置
// 丸める前はなめらかに動くのに、丸めたあとは、何フレームも止まってから、1ピクセルずつ飛ぶ
// Print the screen position of the tracked vertex before and after snapping.
// Before snapping, it moves smoothly. After snapping, it stays still for several frames, then jumps by one pixel.
void print_trace(const Canvas& canvas, Vec3 point, float camera_z, float scene_time) {
    const Vec4 clip = make_view_projection(canvas, camera_z) * Vec4{point.x, point.y, point.z, 1.0f};
    const ScreenVertex exact = to_screen(canvas, Vertex{clip, Vec2{0.0f, 0.0f}});
    const ScreenVertex snapped = snap_to_pixel(exact);
    std::printf("t=%6.3f  distance %6.3f m  exact (%8.3f, %8.3f)  snapped (%4.0f, %4.0f)\n", static_cast<double>(scene_time), static_cast<double>(clip.w),
                static_cast<double>(exact.position.x), static_cast<double>(exact.position.y), static_cast<double>(snapped.position.x), static_cast<double>(snapped.position.y));
}

// 歪みを数えるための、分け方ごとの記録。カメラの位置を変えながら、フレームごとの数を足していく
// Per-subdivision data for measuring distortion. Move the camera and add counts from each frame.
struct Measurement {
    UvError errors[group_count];
    long long triangles[group_count];  // 面の種類ごとの、塗った三角形の数 / Number of triangles drawn for each face group.
    int frames;
};

// カメラを動かして数える範囲。8m は、廊下の眺めが1周する長さ（ポスターが 8m ごとに同じ壁に出てくる）。0.25m ずつ、32 か所で数える
// The range to measure while moving the camera. The view repeats every 8 m (the poster returns to the same wall every 8 m). Measure 32 positions, 0.25 m apart.
const int measure_steps = 32;
const float measure_interval = 0.25f;

// 歪みの表を、コンソールに出す。面の種類ごとに、分け方を行にした表
// Print a distortion table to the console, with subdivisions in rows for each face group.
void print_measurements(const Measurement measurements[], bool split_near_only) {
    std::printf("UV error: how far the affine UV is from the perspective-correct UV, in texels of the image (%s)\n",
                split_near_only ? "only the nearest tiles are split" : "all tiles are split");
    std::printf("camera: 0 to %g m in %d steps. triangles and pixels are the average of one frame. pixels: the shaded pixels of that surface\n",
                static_cast<double>(measure_interval * static_cast<float>(measure_steps)), measure_steps);
    for (int g = 0; g < group_count; g++) {
        std::printf("%s\n", group_names[g]);
        std::printf("  split   triangles/frame   pixels/frame     mean      max    >= 1 texel    >= 4 texels\n");
        for (int k = 0; k < split_count; k++) {
            const Measurement& m = measurements[k];
            const UvError& e = m.errors[g];
            const double frames = static_cast<double>(m.frames);
            const double pixels = static_cast<double>(e.pixels);
            std::printf("  %2d x %-2d %15.0f %14.0f %8.3f %8.2f %10.1f %% %12.1f %%\n", split_choices[k], split_choices[k],
                        static_cast<double>(m.triangles[g]) / frames, pixels / frames, (e.pixels > 0) ? e.sum / pixels : 0.0, static_cast<double>(e.max),
                        (e.pixels > 0) ? 100.0 * static_cast<double>(e.over_one) / pixels : 0.0, (e.pixels > 0) ? 100.0 * static_cast<double>(e.over_four) / pixels : 0.0);
        }
    }
}

// 今の状態を、画面の下の小さな四角の印で示す。選ばれているものだけ明るい
// 左から順に、P、S、分け方 5 つ、F、V、T、M
// The small squares at the bottom show the current settings. The selected one is brighter. From left to right: P, S, the 5 subdivision choices, F, V, T, and M.
void draw_marks(Canvas& canvas, const Settings& settings, bool show_diff, bool trace, bool measuring) {
    const Color lit = from_hex(0xF0F0F0);
    const Color dim = from_hex(0x40405A);
    const int y = canvas.height - 6;
    fill_rect(canvas, 2, y, 8, 4, settings.perspective_correct ? lit : dim);
    fill_rect(canvas, 12, y, 8, 4, settings.snap_vertices ? lit : dim);
    for (int k = 0; k < split_count; k++) {
        fill_rect(canvas, 26 + k * 10, y, 8, 4, (k == settings.split_index) ? lit : dim);
    }
    fill_rect(canvas, 80, y, 8, 4, settings.split_near_only ? lit : dim);
    fill_rect(canvas, 90, y, 8, 4, show_diff ? lit : dim);
    fill_rect(canvas, 100, y, 8, 4, trace ? lit : dim);
    fill_rect(canvas, 110, y, 8, 4, measuring ? lit : dim);
}

// キーが押された瞬間だけ true を返す。押しっぱなしでは1回しか反応しない
// Return true only on the frame when the key is pressed. Holding it down does not trigger it again.
bool key_pressed(Canvas& canvas, int key, bool was_down[]) {
    const bool is_down = canvas.is_key_down(key);
    const bool pressed = is_down && !was_down[key];
    was_down[key] = is_down;
    return pressed;
}

int main() {
    Canvas canvas(320, 180, 4);  // 320×180 の絵を、4倍に拡大して表示する / Display a 320x180 image enlarged 4 times.

    // 画像とモデルを読む。ファイルは、作業フォルダ（Visual Studio の F5 なら、プロジェクトのフォルダ）から探す
    // 画像は、#11 と同じレンガと看板の絵。ティーポットは、UV を持たないので、1色の画像を貼る
    // Load the images and model. Search from the working directory (the project folder when Visual Studio runs with F5).
    // Use the same brick and sign picture images as in Rasterizer #11. The teapot has no UVs, so apply a solid-color image.
    Assets assets;
    const bool is_brick_loaded = load_bmp("brick.bmp", assets.brick);
    const bool is_doodle_loaded = load_bmp("doodle.bmp", assets.doodle);
    const bool is_teapot_loaded = load_obj("teapot.obj", assets.teapot);
    assets.ceiling = make_solid_texture(from_hex(0x5A5A78));
    assets.teapot_texture = make_solid_texture(from_hex(0xA6E68C));

    // 1つでも読めなかったときは、背景を赤くして知らせる。理由は、コンソールに出ている
    // If any file fails to load, show a red background. The console explains why.
    const bool is_loaded = is_brick_loaded && is_doodle_loaded && is_teapot_loaded;

    // 分け方ごとの廊下の部品を、先に全部作る。キーで切り替えるときに、作り直さなくてよい
    // Build hallway parts for every subdivision choice in advance, so switching with a key does not rebuild them.
    std::vector<Corridor> corridors;
    for (int k = 0; k < split_count; k++) {
        corridors.push_back(build_corridor(split_choices[k]));
    }

    const size_t pixel_count = canvas.pixels.size();
    Frame frame = {std::vector<float>(pixel_count, 1.0f), Stats{}};
    // V キーで、全部戻した絵を描くための記録
    // Data for drawing the fully restored image when V is pressed.
    Frame reference = {std::vector<float>(pixel_count, 1.0f), Stats{}};  

    // 今の設定。最初は、全部戻した状態（透視補正あり、丸めなし、1×1）
    // The current settings. Start with the fully restored image: perspective-correct interpolation enabled, no snapping, and 1x1 subdivision.
    Settings settings = {true, false, 0, false, false};
    bool show_diff = false;

    bool paused = false;
    // 止められるように、canvas.time とは別に数える
    // Count separately from canvas.time so the scene can be paused.
    float scene_time = 0.0f;  
    bool was_down[256] = {};

    // 頂点を追いかけているか。追いかける頂点は、T を押した瞬間の、6〜8m 前の壁の上の角
    // Whether a vertex is being tracked. Track the top corner of a wall 6 to 8 m ahead when T is pressed.
    bool trace = false;
    Vec3 trace_point = {};

    // 歪みを数えている途中か。数えている間は、カメラを動かして、1 フレームごとに数える。設定を変えると別の数が混ざるので、変えさせない
    // 分け方 1×1 から 16×16 まで順に数える（F の「近くだけ分ける」は、今の設定のまま）。絵には、透視補正なし・丸めなしの絵が映る
    // Whether a distortion measurement is in progress. Move the camera and count once per frame while measuring. Do not allow settings to change, or counts from different settings would be mixed.
    // Measure each subdivision from 1x1 to 16x16 in order. Keep the current F setting. Show the image with perspective-correct interpolation disabled and snapping off.
    bool measuring = false;
    int measure_level = 0;
    int measure_step = 0;
    Measurement measurements[split_count] = {};

    // 今のフレームの数字を出すか。切り替えたとき、D を押したとき、最初のフレームで出す
    // Whether to print the current frame counts. Print after a setting change, when D is pressed, and on the first frame.
    bool report = true;

    std::printf("corridor: %g m wide, %g m high. each tile is %g m long, with a floor, walls, a ceiling and posters. a teapot stands every %d tiles\n",
                static_cast<double>(corridor_half_width * 2.0f), static_cast<double>(wall_height), static_cast<double>(tile_length), teapot_period);
    std::printf("P: perspective correction   S: snap vertices   1-5: split 1x1 2x2 4x4 8x8 16x16   F: split only the nearest tiles   E: retro look (affine + snap)   N: back to normal\n");
    std::printf("V: show the pixels that differ from the normal drawing   T: trace a vertex   D: count divisions   M: measure the distortion\n");
    std::printf("Space: pause   R: restart   Esc: quit\n");

    while (canvas.update()) {
        if (canvas.is_key_down(key_escape)) {
            break;
        }

        // 設定の切り替え。切り替えたら、今の状態と、そのフレームの数字をコンソールに出す
        // 数えている間は、設定を変えない。でも、押したかどうかの記録は、更新しておく
        // Change the settings. After a change, print the current settings and frame counts to the console.
        // Do not change settings during measurement, but keep updating the key press states.
        bool changed = false;
        const bool is_p = key_pressed(canvas, 'P', was_down);
        const bool is_s = key_pressed(canvas, 'S', was_down);
        const bool is_e = key_pressed(canvas, 'E', was_down);
        const bool is_n = key_pressed(canvas, 'N', was_down);
        const bool is_f = key_pressed(canvas, 'F', was_down);
        if (!measuring) {
            if (is_p) {
                settings.perspective_correct = !settings.perspective_correct;
                changed = true;
            }
            if (is_s) {
                settings.snap_vertices = !settings.snap_vertices;
                changed = true;
            }
            if (is_f) {
                settings.split_near_only = !settings.split_near_only;
                changed = true;
            }
            if (is_e) {
                settings.perspective_correct = false;
                settings.snap_vertices = true;
                changed = true;
            }
            if (is_n) {
                settings = Settings{true, false, 0, false, false};
                changed = true;
            }
        }
        for (int k = 0; k < split_count; k++) {
            if (key_pressed(canvas, '1' + k, was_down) && !measuring) {
                settings.split_index = k;
                changed = true;
            }
        }
        if (changed) {
            report = true;
        }

        if (key_pressed(canvas, 'V', was_down)) {
            show_diff = !show_diff;
            report = true;
            std::printf("show differences from the normal drawing: %s (yellow: the pixels whose color differs by more than %d from the drawing with perspective correction on and snapping off)\n", show_diff ? "on" : "off", difference_threshold);
        }
        if (key_pressed(canvas, 'D', was_down)) {
            report = true;
        }
        if (key_pressed(canvas, 'T', was_down) && !measuring) {
            trace = !trace;
            if (trace) {
                // 6m より先の、タイルの境目の、壁の一番上の角。ここは、どの分け方でも頂点がある
                // The top corner of the wall at a tile boundary more than 6 m ahead. Every subdivision choice has a vertex here.
                const float now_z = scene_time * camera_speed;
                trace_point = Vec3{-corridor_half_width, wall_height, std::ceil((now_z + 6.0f) / tile_length) * tile_length};
                std::printf("trace: on. following the top corner of the left wall at z = %g m (x, y are pixels on the 320 x 180 screen)\n", static_cast<double>(trace_point.z));
            } else {
                std::printf("trace: off\n");
            }
        }
        if (key_pressed(canvas, 'M', was_down) && !measuring) {
            measuring = true;
            measure_level = 0;
            measure_step = 0;
            for (int k = 0; k < split_count; k++) {
                measurements[k] = Measurement{};
            }
            std::printf("measuring the distortion (the picture shows the affine drawing, split 1x1 to 16x16%s)...\n", settings.split_near_only ? ", only the nearest tiles" : "");
        }
        if (key_pressed(canvas, key_space, was_down)) {
            paused = !paused;
            std::printf("paused: %s\n", paused ? "yes" : "no");
        }
        if (key_pressed(canvas, 'R', was_down)) {
            scene_time = 0.0f;
        }
        const bool is_moving = !paused && !measuring;
        if (is_moving) {
            scene_time += canvas.delta_time;
        }

        // カメラの位置。一定の速さで前に進む。数えている間は、数えるための位置
        // Camera position. It moves forward at a constant speed. During measurement, use the position for the current step.
        float camera_z = scene_time * camera_speed;
        Settings used = settings;
        if (measuring) {
            camera_z = static_cast<float>(measure_step) * measure_interval;
            used = Settings{false, false, measure_level, settings.split_near_only, true};
        }

        if (is_loaded) {
            render_scene(canvas, frame, used, corridors, assets, camera_z, scene_time);
        } else {
            std::fill(canvas.pixels.begin(), canvas.pixels.end(), from_hex(0x801818));
        }

        // V のときは、全部戻した絵を描いて、今の絵と比べる。数えている間は、比べない
        // When V is on, draw the fully restored image and compare it with the current image. Skip the comparison during measurement.
        int different = -1;
        if (show_diff && !measuring && is_loaded) {
            const std::vector<Color> current = canvas.pixels;
            const Settings normal = {true, false, settings.split_index, false, false};
            render_scene(canvas, reference, normal, corridors, assets, camera_z, scene_time);
            different = draw_difference(canvas, current);
        }

        if (measuring) {
            // 今のフレームの歪みを、分け方ごとの記録に足す
            // Add this frame's distortion data to the record for the current subdivision.
            Measurement& m = measurements[measure_level];
            for (int g = 0; g < group_count; g++) {
                add_uv_error(m.errors[g], frame.stats.uv_error[g]);
            }
            for (int g = 0; g < group_count; g++) {
                m.triangles[g] += frame.stats.group_triangles[g];
            }
            m.frames++;

            measure_step++;
            if (measure_step >= measure_steps) {
                measure_step = 0;
                measure_level++;
                if (measure_level >= split_count) {
                    measuring = false;
                    print_measurements(measurements, settings.split_near_only);
                }
            }
        } else if (report) {
            print_settings(settings);
            print_stats(settings, frame.stats);
            if (different >= 0) {
                std::printf("  pixels that clearly differ from the normal drawing: %d of %d (%.1f %%)\n", different, canvas.width * canvas.height,
                            100.0 * static_cast<double>(different) / static_cast<double>(canvas.width * canvas.height));
            }
            report = false;
        }

        if (trace && is_moving) {
            const Vec4 clip = make_view_projection(canvas, camera_z) * Vec4{trace_point.x, trace_point.y, trace_point.z, 1.0f};
            if (clip.w < camera_near) {
                trace = false;
                std::printf("trace: off (the vertex is behind the camera)\n");
            } else {
                print_trace(canvas, trace_point, camera_z, scene_time);
            }
        }

        draw_marks(canvas, settings, show_diff, trace, measuring);
        canvas.present();
    }
}
