// 番外編「Zファイティングと深度の精度」の実験用プログラム
// ラスタライザー編 #10 までのレンダラー（深度バッファ、背面カリング、面の法線とランバート）で、まっすぐ奥へ続く長い廊下を描く
// 壁には、紙1枚ぶん（0.2mm）だけ浮かせたポスターと、床との境目に沿った巾木（壁の一番下の板）が貼ってある
// ニア・ファー・深度の持ち方を変えて、ポスターや巾木が壁に負ける（Zファイティング）様子を見る
// カメラは自動でゆっくり前に進む（キーでは動かさない）。1 = 1m
//
// 操作
//   1 2 3 … ニアを 0.01 / 0.1 / 1 にする
//   4 5 6 … ファーを 1000 / 100 / 50 にする
//   Z     … reversed-Z（深度を逆向きにして、手前を 1、奥を 0 にする）の入り切り
//   B     … 深度を 16 ビットの整数に丸めて持つかどうかの入り切り
//   V     … 左右に並べる（左：ふつうの深度、右：reversed-Z。どちらも、同じカメラで描いた廊下の左半分。ニア・ファー・16 ビットは今のまま）
//   W     … 壁に負けたポスターと巾木のピクセルを、緑に光らせる
//   T     … 距離ごとの深度の表を、コンソールに出す
//   C     … 縞が出始める距離を数える（カメラを 0〜20m の間で動かして、壁に負けたポスターと巾木のピクセルを数え、結果を表にして出す）
//   Space … 止める、動かす
//   R     … カメラを最初の位置に戻す
//   Esc   … 終わる
// 切り替えたときは、今のニア・ファー・reversed-Z・16 ビットの状態をコンソールに出す
// 画面の下の小さな四角の印は、今の状態（明るいのが選ばれている）。左から順に、ニア 3 つ、ファー 3 つ、Z、B、V、W
// Test program for the extra episode "Z-Fighting and Depth Precision".
// Draw a long hallway with the renderer from Rasterizer #10 (depth buffer, back-face culling, face normals, and Lambert shading).
// Posters float one sheet of paper (0.2 mm) off the walls. Baseboards run along the floor-wall seams.
// Change the near plane, far plane, and depth format to see when the posters and baseboards lose to the walls (z-fighting).
// The camera moves forward slowly by itself. It does not move with keys. 1 = 1 m
// 
// Controls
// 1 2 3 ... Set the near plane to 0.01 / 0.1 / 1
// 4 5 6 ... Set the far plane to 1000 / 100 / 50
// Z     ... Toggle reversed-Z (reverse depth so near is 1 and far is 0)
// B     ... Toggle rounding depth to a 16-bit integer
// V     ... Show both views side by side (normal depth on the left, reversed-Z on the right). Both use the same camera and the left half of the hallway. Keep the current near plane, far plane, and 16-bit setting.
// W     ... Light up pixels where the posters or baseboards lose to a wall
// T     ... Print a depth table by distance to the console
// C     ... Measure where stripes begin. Move the camera from 0 to 20 m, count poster and baseboard pixels that lose to a wall, and print a table of the results.
// Space ... Pause or resume
// R     ... Return the camera to its starting position
// Esc   ... Exit
// When a setting changes, print the current near plane, far plane, reversed-Z, and 16-bit settings to the console.
// The small squares at the bottom show the current settings. The selected one is brighter. From left to right: the 3 near-plane choices, 3 far-plane choices, Z, B, V, and W.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <numbers>
#include <vector>

#include "framework/canvas.h"

// 画面上の位置。ピクセルの間の位置も表せるように、小数で持つ
// Screen position stored as decimals so it can represent positions between pixels.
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

Vec3 operator-(Vec3 a, Vec3 b) {
    return Vec3{a.x - b.x, a.y - b.y, a.z - b.z};
}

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
// 値の大きさは、a, b, p を頂点とする三角形の面積の2倍になっている
// Return a positive value if p is to the right of the directed line from a to b, a negative value if it is to the left, or 0 if it is on the line.
// The magnitude is twice the area of the triangle with a, b, and p as its vertices.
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

// 色を s 倍にする。1 より小さければ暗く、大きければ明るくなる
// 0〜255 を超えると uint8_t に入りきらず、壊れた色になる。だから 255 で止める
// Scale a color by s. Values below 1 make it darker; values above 1 make it brighter.
// Values above 255 do not fit in uint8_t and make a broken color, so clamp to 255.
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

// 透視投影の行列。カメラは原点にいて、+Z（奥）を向いている。#08 と同じ
// この行列を掛けて w で割ると、z が near_z で 0、far_z で 1 になる
// Perspective projection matrix. The camera is at the origin and looks along +Z. Same as in Rasterizer #08.
// After multiplying by this matrix and dividing by w, z is 0 at near_z and 1 at far_z.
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

// w で割ってから、画面のピクセルの位置と深度にする。#08 と同じ
// カメラの後ろ（w が 0 以下）の点は、ここでは正しく扱えない。draw_mesh が、カメラのすぐ前の三角形ごと捨てている
// Divide by w, then convert to screen pixel coordinates and depth. Same as in Rasterizer #08.
// Points behind the camera (w <= 0) are not handled correctly here. draw_mesh discards any triangle with a vertex very close in front of the camera.
Vec3 to_screen(const Canvas& canvas, Vec4 clip) {
    const float nx = clip.x / clip.w;
    const float ny = clip.y / clip.w;
    const float depth = clip.z / clip.w;

    const float sx = (nx + 1.0f) * 0.5f * static_cast<float>(canvas.width);
    const float sy = (1.0f - ny) * 0.5f * static_cast<float>(canvas.height);
    return Vec3{sx, sy, depth};
}

// 実験の場面。1 = 1m
// 縦の視野角は 30 度（#10 までの 50 度より狭い）。奥の壁やポスターを、画面の上で大きく見せるため
// The test scene. 1 = 1 m
// The vertical field of view is 30 degrees, narrower than the 50 degrees used through Rasterizer #10. This makes the far wall and posters appear larger on screen.
const float fov_y_degrees = 30.0f;
const float corridor_half_width = 1.5f;  // 廊下の幅の半分。幅は 3m / Half the hallway width. The full width is 3 m.
const float floor_y = -1.6f;  // カメラの高さを y = 0 として、床は 1.6m 下 / The camera is at y = 0, so the floor is 1.6 m below it.
const float ceiling_y = 1.4f;  // 天井は 1.4m 上。廊下の高さは 3m / The ceiling is 1.4 m above the camera. The hallway is 3 m high.
const float corridor_length = 700.0f;  // 廊下の長さ。z = 0 から奥へ / The hallway length, from z = 0 toward the far end.
// 床・壁・天井は、この長さの四角形に区切って作る（理由は draw_mesh のコメント）
// Build the floor, walls, and ceiling from rectangles of this length. See the draw_mesh comment for why.
const float tile_length = 1.0f;  
// 床と天井を壁の外へ、壁を床と天井の外へ、これだけ伸ばして、めり込ませる
// Extend the floor and ceiling past the walls, and the walls past the floor and ceiling, by this amount so they overlap.
const float overlap = 0.3f;  
// ポスターと巾木を壁から浮かせる量。0.2mm（紙の厚みくらい）。浮かせる量が小さいほど、Zファイティングが近くから出る
// How far the posters and baseboards float off the walls. 0.2 mm is about one sheet of paper. A smaller gap makes z-fighting appear closer to the camera.
const float poster_lift = 0.0002f;  
// 巾木（壁の一番下に貼る板）の高さ。床と壁の境目に、壁と同じ向きの面を置くため
// The height of each baseboard, the board along the bottom of a wall. It places a face facing the same way as the wall along the floor-wall seam.
const float baseboard_height = 0.15f;  
const float poster_width = 2.0f;  // ポスターの、廊下に沿った長さ / The length of a poster along the hallway.
const float poster_bottom_y = -0.5f;
const float poster_top_y = 0.8f;
const float poster_first_z = 4.0f;  // 左の壁の、一番手前のポスターの手前の端 / The near edge of the first poster on the left wall.
// 同じ壁の、隣のポスターまでの間隔。右の壁は、半分ずらして貼る
// The spacing to the next poster on the same wall. Posters on the right wall are offset by half this amount.
const float poster_period = 5.0f;  
const float camera_speed = 2.0f;  // カメラが前に進む速さ（m/秒） / The camera speed in meters per second.
// 20m 進んだら最初に戻る。ポスターの間隔の 4 つぶんなので、戻っても同じ眺めが続く
// Return to the start after moving 20 m. This is four poster intervals, so the same view repeats after the camera loops.
const float camera_loop = 20.0f;  
// カメラからこれより近くに頂点がある三角形は、描かずに捨てる（draw_mesh のコメントを見る）
// Discard any triangle with a vertex closer to the camera than this. See the draw_mesh comment.
const float min_w = 0.5f;  

// 色。床・壁・天井・ポスターが見分けやすいように、色相を離してある
// Colors. Their hues are spaced apart so the floor, walls, ceiling, and posters are easy to tell apart.
const Color background = from_hex(0x101030);
const Color floor_color = from_hex(0xB08A5A);
const Color ceiling_color = from_hex(0xC8C8D8);
const Color wall_color = from_hex(0x4A68A8);
const Color baseboard_color = from_hex(0xF0F0F0);
const Color left_poster_color = from_hex(0xFFD830);
const Color right_poster_color = from_hex(0xFF5078);
const Color highlight_color = from_hex(0x00FF40);

// 面から光へ向かう向き。右上の手前に光源がある（#10 と同じ考え方）
// The direction from a face toward the light. The light is above and to the right, in front of the camera. Same idea as in Rasterizer #10.
const Vec3 to_light = normalize(Vec3{0.5f, 1.0f, -0.3f});
const float ambient = 0.55f;  // 光が当たらない面も、これだけは明るくする / Keep at least this much light on faces that receive no light.

// 面の番号。どの面が深度テストに勝ったかを、ピクセルごとに覚えるために使う
// The face ID. Store it for each pixel to remember which face passed the depth test.
const int id_floor = 1;
const int id_ceiling = 2;
const int id_left_wall = 3;
const int id_right_wall = 4;
const int id_left_baseboard = 5;
const int id_right_baseboard = 6;
const int first_poster_id = 10;  // ポスターは、10 番から 1 枚ずつ番号を付ける / Number the posters starting at 10, one number per poster.

// ニアとファーの選べる値。1 2 3 キーと 4 5 6 キーが、ここの何番目かに対応する
// The available near and far plane values. Keys 1, 2, 3 and 4, 5, 6 select the corresponding entries here.
const int choice_count = 3;
const float near_choices[choice_count] = {0.01f, 0.1f, 1.0f};
const float far_choices[choice_count] = {1000.0f, 100.0f, 50.0f};

// 深度の持ち方と、ニア・ファー。キーで切り替える
// Depth format, near plane, and far plane. Change them with the keys.
struct Settings {
    float near_z;
    float far_z;
    bool reversed;  // true なら、reversed-Z。手前が 1、奥が 0 になる / If true, use reversed-Z: near is 1 and far is 0.
    bool use_16bit;  // true なら、深度を 16 ビットの整数（0〜65535）に丸めて持つ / If true, round depth to a 16-bit integer from 0 to 65535.
};

// Settings に合わせた透視投影の行列を作る
// reversed-Z は、ニアとファーを入れ替えて渡すだけ。そうすると、ニアで 1、ファーで 0 になる
// Build the perspective projection matrix for these Settings.
// For reversed-Z, just swap the near and far values. Then near maps to 1 and far maps to 0.
Mat4 make_projection(const Settings& settings, float aspect) {
    const float fov_y = to_radians(fov_y_degrees);
    if (settings.reversed) {
        return perspective(fov_y, aspect, settings.far_z, settings.near_z);
    }
    return perspective(fov_y, aspect, settings.near_z, settings.far_z);
}

// 深度バッファを消すときの値。「一番奥」の深度で、どんなものを塗っても、これより手前になる
// reversed-Z では、奥が 0 なので、消す値も 0 にする
// The value used to clear the depth buffer. It represents the farthest depth, so any drawn object is closer than this value.
// With reversed-Z, far is 0, so clear to 0 as well.
float cleared_depth(const Settings& settings) {
    return settings.reversed ? 0.0f : 1.0f;
}

// depth が、バッファに入っている stored より手前かを返す
// reversed-Z では、大きいほうが手前なので、比べる向きも逆になる
// Return whether depth is closer than the stored value in the buffer.
// With reversed-Z, larger values are closer, so reverse the comparison too.
bool is_nearer(const Settings& settings, float depth, float stored) {
    return settings.reversed ? depth > stored : depth < stored;
}

// 16 ビットのときは、深度を 0〜65535 の整数に丸めてから、0〜1 に戻す。比べるのも書くのも、丸めた値
// 丸めない（float のまま）ときは、そのまま返す
// With 16-bit depth, round depth to an integer from 0 to 65535, then convert it back to 0 to 1. Use the rounded value for both comparisons and writes.
// If depth is not rounded (it stays as a float), return it as is.
float round_depth(const Settings& settings, float depth) {
    if (!settings.use_16bit) {
        return depth;
    }
    // 0.5 を足してから切り捨てると、四捨五入になる
    // Adding 0.5 before truncating rounds the value.
    return std::floor(depth * 65535.0f + 0.5f) / 65535.0f;  
}

// 三角形の集まり。#09 と同じく、頂点の位置の並びと、三角形の番号の並びを別々に持つ
// ids は、三角形ごとの面の番号。どの面が深度テストに勝ったかを調べるために使う
// A collection of triangles. As in Rasterizer #09, keep the vertex positions and triangle indices in separate arrays.
// ids stores a face ID for each triangle. Use it to check which face passed the depth test.
struct Mesh {
    std::vector<Vec3> positions;
    std::vector<int> indices;  // 3つで1つの三角形 / Three entries make one triangle.
    std::vector<int> ids;  // 三角形 1 つにつき 1 つ / One entry for each triangle.
};

// 四角形を、三角形 2 枚にして mesh に足す。角 a, b, c, d は、表から見て時計回りに並べる
// Split a rectangle into two triangles and add them to mesh. Order corners a, b, c, d clockwise as seen from the front.
void add_quad(Mesh& mesh, Vec3 a, Vec3 b, Vec3 c, Vec3 d, int id) {
    const int first = static_cast<int>(mesh.positions.size());
    mesh.positions.push_back(a);
    mesh.positions.push_back(b);
    mesh.positions.push_back(c);
    mesh.positions.push_back(d);
    const int quad[6] = {0, 1, 2, 0, 2, 3};
    for (int i = 0; i < 6; i++) {
        mesh.indices.push_back(first + quad[i]);
    }
    mesh.ids.push_back(id);
    mesh.ids.push_back(id);
}

// 廊下の部品。メッシュと、その色
// A hallway part: its mesh and color.
struct Part {
    Mesh mesh;
    Color color;
};

// 廊下の全部。描く順番は draw_corridor が決める
// The whole hallway. draw_corridor sets the drawing order.
struct Corridor {
    Part floor;
    Part ceiling;
    Part left_wall;
    Part right_wall;
    Part left_baseboard;
    Part right_baseboard;
    Part left_posters;
    Part right_posters;
    int poster_count;
};

// 廊下を作る。カメラが動いても廊下は動かない。動くのはカメラのほう
// 床と天井は壁の外まで、壁は床と天井の外まで伸ばして、めり込ませる。こうすると、壁と床の境目に隙間ができない
// ただし、直角に交わる面どうしは、境目のすぐ横でも深度が大きく違うので、float の深度では、Zファイティングは起きない。起きるのは、壁にほとんど重なっている面（巾木とポスター）だけ
// Build the hallway. The hallway stays still when the camera moves; only the camera moves.
// Extend the floor and ceiling past the walls, and the walls past the floor and ceiling, so the surfaces overlap. This prevents gaps at the floor-wall seams.
// Perpendicular faces have very different depth values even close to their seams, so float depth does not cause z-fighting between them. Z-fighting only occurs on faces almost overlapping a wall (the baseboards and posters).
Corridor build_corridor() {
    Corridor corridor = {};
    corridor.floor.color = floor_color;
    corridor.ceiling.color = ceiling_color;
    corridor.left_wall.color = wall_color;
    corridor.right_wall.color = wall_color;
    corridor.left_baseboard.color = baseboard_color;
    corridor.right_baseboard.color = baseboard_color;
    corridor.left_posters.color = left_poster_color;
    corridor.right_posters.color = right_poster_color;

    const float h = corridor_half_width;
    const float side = h + overlap;  // 床と天井の、左右の端 / The left and right edges of the floor and ceiling.
    const float low = floor_y - overlap;  // 壁の、下の端 / The bottom edge of the wall.
    const float high = ceiling_y + overlap;  // 壁の、上の端 / The top edge of the wall.
    // 左の壁に貼るものの、x の位置。壁から poster_lift だけ手前（廊下の中）
    // The x position of an object on the left wall. It is poster_lift toward the camera, inside the hallway.
    const float lx = -h + poster_lift;  
    const float rx = h - poster_lift;
    const float baseboard_top = floor_y + baseboard_height;
    const int tile_count = static_cast<int>(corridor_length / tile_length);
    for (int i = 0; i < tile_count; i++) {
        const float z0 = static_cast<float>(i) * tile_length;
        const float z1 = z0 + tile_length;
        // 四角形の角は、どれも表から見て時計回り。床は上から、天井は下から、左の壁は右から、右の壁は左から見たときの向き
        // Order every quad’s corners clockwise as seen from its front: floor from above, ceiling from below, left wall from the right, and right wall from the left.
        add_quad(corridor.floor.mesh, Vec3{-side, floor_y, z0}, Vec3{-side, floor_y, z1}, Vec3{side, floor_y, z1}, Vec3{side, floor_y, z0}, id_floor);
        add_quad(corridor.ceiling.mesh, Vec3{-side, ceiling_y, z0}, Vec3{side, ceiling_y, z0}, Vec3{side, ceiling_y, z1}, Vec3{-side, ceiling_y, z1}, id_ceiling);
        add_quad(corridor.left_wall.mesh, Vec3{-h, high, z0}, Vec3{-h, high, z1}, Vec3{-h, low, z1}, Vec3{-h, low, z0}, id_left_wall);
        add_quad(corridor.right_wall.mesh, Vec3{h, high, z1}, Vec3{h, high, z0}, Vec3{h, low, z0}, Vec3{h, low, z1}, id_right_wall);

        // 巾木。床と壁の境目に沿って、壁に貼る板。向きは、貼った壁と同じ
        // A baseboard, a board attached to the wall along the floor-wall seam. It faces the same way as the wall.
        add_quad(corridor.left_baseboard.mesh, Vec3{lx, baseboard_top, z0}, Vec3{lx, baseboard_top, z1}, Vec3{lx, floor_y, z1}, Vec3{lx, floor_y, z0}, id_left_baseboard);
        add_quad(corridor.right_baseboard.mesh, Vec3{rx, baseboard_top, z1}, Vec3{rx, baseboard_top, z0}, Vec3{rx, floor_y, z0}, Vec3{rx, floor_y, z1}, id_right_baseboard);
    }

    // ポスター。左と右で、半分ずらして貼る
    // Posters are offset by half an interval on the left and right walls.
    int next_id = first_poster_id;
    for (float z0 = poster_first_z; z0 + poster_width < corridor_length; z0 += poster_period) {
        const float lz0 = z0;
        const float lz1 = z0 + poster_width;
        add_quad(corridor.left_posters.mesh, Vec3{lx, poster_top_y, lz0}, Vec3{lx, poster_top_y, lz1}, Vec3{lx, poster_bottom_y, lz1}, Vec3{lx, poster_bottom_y, lz0}, next_id);
        next_id++;

        const float rz0 = z0 + poster_period * 0.5f;
        const float rz1 = rz0 + poster_width;
        add_quad(corridor.right_posters.mesh, Vec3{rx, poster_top_y, rz1}, Vec3{rx, poster_top_y, rz0}, Vec3{rx, poster_bottom_y, rz0}, Vec3{rx, poster_bottom_y, rz1}, next_id);
        next_id++;
    }
    corridor.poster_count = next_id - first_poster_id;
    return corridor;
}

// 1 フレームぶんの、ピクセルごとの記録
// Per-pixel data for one frame.
struct Frame {
    // 深度バッファ。canvas.pixels と同じ並び
    // The depth buffer, in the same order as canvas.pixels.
    std::vector<float> depth_buffer;  
    // 深度テストに勝って、色を塗った面の番号。何も塗られていなければ 0
    // The ID of the face that passed the depth test and wrote a color. 0 means nothing was drawn.
    std::vector<int> winner;  
    // 三角形の中に入った、最後の面の番号。深度テストの結果は関係ない。巾木とポスターは壁のあとに描くので、その中なら必ず巾木かポスターの番号になる
    // The ID of the last face whose triangle covered this pixel, regardless of the depth test. Since baseboards and posters are drawn after the walls, a covered pixel must belong to a baseboard or poster.
    std::vector<int> covered;  
};

// a, b, c を頂点とする三角形の中を、color で塗る。#10 の fill_triangle に、深度の持ち方（settings）と、面の番号（id）の記録を足したもの
// 頂点の x, y は画面のピクセルの位置で、z は w で割ったあとの深度
// Fill the inside of triangle a, b, c with color. This extends the Rasterizer #10 fill_triangle with the depth mode (settings) and face ID (id).
// The vertex x and y values are screen pixel positions, and z is depth after dividing by w.
void fill_triangle(Canvas& canvas, Frame& frame, const Settings& settings, Vec3 a, Vec3 b, Vec3 c, Color color, int id) {
    const Vec2 a_xy = to_vec2(a);
    const Vec2 b_xy = to_vec2(b);
    const Vec2 c_xy = to_vec2(c);

    // 三角形全体の面積の2倍。0 以下のときは、塗らずに終わる
    // Twice the triangle area. If it is 0 or less, stop without drawing.
    const float area = edge_function(a_xy, b_xy, c_xy);
    if (area <= 0.0f) {
        return;
    }

    // 三角形をぎりぎり囲む四角形を求めて、画面の中に切り詰める
    // Find the smallest rectangle around a triangle and clip it to the screen.
    const float last_x = static_cast<float>(canvas.width - 1);
    const float last_y = static_cast<float>(canvas.height - 1);
    const float box_min_x = std::clamp(std::min(a.x, std::min(b.x, c.x)), 0.0f, last_x);
    const float box_max_x = std::clamp(std::max(a.x, std::max(b.x, c.x)), 0.0f, last_x);
    const float box_min_y = std::clamp(std::min(a.y, std::min(b.y, c.y)), 0.0f, last_y);
    const float box_max_y = std::clamp(std::max(a.y, std::max(b.y, c.y)), 0.0f, last_y);

    const int min_x = static_cast<int>(std::floor(box_min_x));
    const int max_x = static_cast<int>(std::ceil(box_max_x));
    const int min_y = static_cast<int>(std::floor(box_min_y));
    const int max_y = static_cast<int>(std::ceil(box_max_y));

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
                // 深度は、重心座標で混ぜる。#08 と同じ
                // Interpolate depth with barycentric coordinates. Same as in Rasterizer #08.
                const float w0 = e0 / area;
                const float w1 = e1 / area;
                const float w2 = e2 / area;

                // 16 ビットのときは、混ぜた深度を丸める。深度バッファに入る値と、比べる値が、同じ丸め方になる
                // With 16-bit depth, round the interpolated depth so it uses the same rounding as the value in the depth buffer.
                const float depth = round_depth(settings, w0 * a.z + w1 * b.z + w2 * c.z);

                const int index = y * canvas.width + x;
                frame.covered[index] = id;

                // 今までに塗ったものより手前のときだけ、塗る。比べる向きは、reversed-Z のとき逆になる
                // Draw only when the value is closer than anything drawn so far. Reverse the comparison for reversed-Z.
                if (is_nearer(settings, depth, frame.depth_buffer[index])) {
                    frame.depth_buffer[index] = depth;
                    frame.winner[index] = id;
                    set_pixel(canvas, x, y, color);
                }
            }
        }
    }
}

// 三角形 a, b, c の法線。面に垂直で、長さが1の向き。#10 と同じ
// The normal of triangle a, b, c. It is a unit direction perpendicular to the face. Same as in Rasterizer #10.
Vec3 face_normal(Vec3 a, Vec3 b, Vec3 c) {
    return normalize(cross(b - a, c - a));
}

// mesh の三角形を、1つずつ塗る。裏を向いた三角形は、塗らずに捨てる
// 廊下は動かないので、#10 の model は要らない。カメラの動きは view_projection に入っている
// 廊下は 1m ごとの小さな四角形でできている。カメラが進むと、カメラより後ろに頂点が回る三角形が出る。大きな四角形 1 枚だと、毎フレーム切り直さないと描けない
// カメラのすぐ前（w が min_w より小さい）に頂点がある三角形は、描かずに捨てる。その部分は、視野角が狭いので、画面の外にある
// ニアできちんと切る方法は、#12 で作る
// Draw each triangle in mesh. Discard back-facing triangles.
// The hallway does not move, so it does not need the model matrix from Rasterizer #10. Camera movement is included in view_projection.
// The hallway uses small rectangles every 1 m. As the camera moves, some triangles end up behind it. One large rectangle would need to be clipped again every frame.
// Discard any triangle with a vertex very close in front of the camera (w is less than min_w). That part is outside the screen because the field of view is narrow.
// We will make proper near-plane clipping in Rasterizer #12.
void draw_mesh(Canvas& canvas, Frame& frame, const Settings& settings, const Mesh& mesh, const Mat4& view_projection, Color base_color) {
    // 頂点を先に全部、画面の位置・深度にする。w は、カメラからの距離（カメラの向きに沿った距離）と同じ
    // Convert all vertices to screen positions and depth first. w is the distance from the camera along its viewing direction.
    std::vector<Vec3> screen;
    std::vector<float> w;
    screen.reserve(mesh.positions.size());
    w.reserve(mesh.positions.size());
    for (const Vec3& p : mesh.positions) {
        const Vec4 clip = view_projection * Vec4{p.x, p.y, p.z, 1.0f};
        screen.push_back(to_screen(canvas, clip));
        w.push_back(clip.w);
    }

    const int triangle_count = static_cast<int>(mesh.indices.size() / 3);
    for (int i = 0; i < triangle_count; i++) {
        const int ia = mesh.indices[i * 3];
        const int ib = mesh.indices[i * 3 + 1];
        const int ic = mesh.indices[i * 3 + 2];

        if (w[ia] < min_w || w[ib] < min_w || w[ic] < min_w) {
            continue;
        }

        const Vec3 a = screen[ia];
        const Vec3 b = screen[ib];
        const Vec3 c = screen[ic];

        // 画面の上で反時計回りなら、裏を向いている。塗る前に、ここで捨てる（背面カリング）
        // If a triangle is counterclockwise on screen, it faces backward. Skip it here before filling (back-face culling).
        if (edge_function(to_vec2(a), to_vec2(b), to_vec2(c)) <= 0.0f) {
            continue;
        }

        // 法線は、世界の中の位置から求める。廊下は動かないので、メッシュの位置がそのまま世界の位置
        // Find normals from positions in world space. The hallway does not move, so mesh positions are already in world space.
        const Vec3 normal = face_normal(mesh.positions[ia], mesh.positions[ib], mesh.positions[ic]);

        // ランバートの式。#10 と同じ
        // Lambert shading. Same as in Rasterizer #10.
        const float diffuse = std::max(0.0f, dot(normal, to_light));
        const float light = ambient + (1.0f - ambient) * diffuse;

        fill_triangle(canvas, frame, settings, a, b, c, scale_color(base_color, light), mesh.ids[i]);
    }
}

// 廊下を描く。巾木とポスターは、壁のあとに描く。同じ深度のときは、先に描いたほうが勝つので、描く順番でも縞の出方が変わる
// 先に描くと、同じ深度のときにポスターが勝って、縞が出にくくなる
// Draw the hallway. Draw baseboards and posters after the walls. When depths are equal, the first surface drawn wins, so the drawing order also changes the stripes.
// Drawing the posters first makes them win at equal depth and reduces the stripes.
void draw_corridor(Canvas& canvas, Frame& frame, const Settings& settings, const Corridor& corridor, const Mat4& view_projection) {
    const Part* parts[8] = {&corridor.floor, &corridor.ceiling, &corridor.left_wall, &corridor.right_wall, &corridor.left_baseboard, &corridor.right_baseboard, &corridor.left_posters, &corridor.right_posters};
    for (const Part* part : parts) {
        draw_mesh(canvas, frame, settings, part->mesh, view_projection, part->color);
    }
}

// 画面の真ん中から数えて k 番目の列（0 が一番真ん中）に映る、壁に貼ったもの（ポスターと巾木）までの距離を返す
// カメラの向きに沿った距離で、深度の計算に使う z と同じもの
// 壁に平行な面は、画面の真ん中からの横のずれが分かれば、距離が決まる（横のずれ = 焦点距離 × 横の位置 ÷ 距離）
// focal_px は、焦点距離をピクセルで表したもの。縦の視野角と画面の高さから決まる
// Return the distance to a wall object (poster or baseboard) at column k, counted from the center of the screen (0 is the center column).
// This is the distance along the camera direction, the same z used for depth.
// For a plane parallel to the wall, the distance follows from its horizontal offset from the screen center (horizontal offset = focal length × horizontal position ÷ distance).
// focal_px is the focal length in pixels, based on the vertical field of view and screen height.
float column_distance(int k, float focal_px) {
    return focal_px * (corridor_half_width - poster_lift) / (static_cast<float>(k) + 0.5f);
}

// 画面の列 x が、真ん中から数えて何番目か。真ん中の左右の列が、どちらも 0 番
// The screen column x, counted from the center. Both columns beside the center are column 0.
int column_from_center(const Canvas& canvas, int x) {
    const int half = canvas.width / 2;
    return (x < half) ? (half - 1 - x) : (x - half);
}

// 面の番号 id が、壁に貼ったもの（巾木かポスター）か
// Whether face ID id belongs to an object attached to a wall (a baseboard or poster).
bool is_decal(int id) {
    return id == id_left_baseboard || id == id_right_baseboard || id >= first_poster_id;
}

// ピクセル (x, y) が、壁に負けた、壁に貼ったもののピクセルかを返す
// 巾木もポスターも、壁より必ず手前にある。だから、その中なのに、塗ったのがそれではなければ、深度の誤差のせいで負けたことになる
// ファーより奥は何も描かれないので、数えない
// Return whether pixel (x, y) belongs to a wall object that lost to the wall.
// Baseboards and posters are always in front of the wall. If one covers the pixel but another face was drawn there, it lost because of depth precision.
// Do not count anything beyond the far plane, where nothing is drawn.
bool is_lost_pixel(const Canvas& canvas, const Frame& frame, const Settings& settings, float focal_px, int x, int y) {
    const int index = y * canvas.width + x;
    const int id = frame.covered[index];
    if (!is_decal(id)) {
        return false;
    }
    const float distance = column_distance(column_from_center(canvas, x), focal_px);
    if (distance < settings.near_z || distance > settings.far_z) {
        return false;
    }
    return frame.winner[index] != id;
}

// 負けたピクセルを、highlight_color にする
// Set the losing pixel to highlight_color.
void highlight_lost_pixels(Canvas& canvas, const Frame& frame, const Settings& settings, float focal_px) {
    for (int y = 0; y < canvas.height; y++) {
        for (int x = 0; x < canvas.width; x++) {
            if (is_lost_pixel(canvas, frame, settings, focal_px, x, y)) {
                set_pixel(canvas, x, y, highlight_color);
            }
        }
    }
}

// 1 フレームぶんの絵を、canvas.pixels に描く。camera_z は、カメラの z の位置
// Draw one frame into canvas.pixels. camera_z is the camera z position.
void render_scene(Canvas& canvas, Frame& frame, const Settings& settings, const Corridor& corridor, float camera_z, bool highlight) {
    const float aspect = static_cast<float>(canvas.width) / static_cast<float>(canvas.height);
    const Mat4 projection = make_projection(settings, aspect);

    // カメラが前に進むのは、世界を後ろへ動かすのと同じ
    // Moving the camera forward is the same as moving the world backward.
    const Mat4 view = translate(0.0f, 0.0f, -camera_z);
    const Mat4 view_projection = projection * view;

    std::fill(canvas.pixels.begin(), canvas.pixels.end(), background);
    std::fill(frame.depth_buffer.begin(), frame.depth_buffer.end(), cleared_depth(settings));
    std::fill(frame.winner.begin(), frame.winner.end(), 0);
    std::fill(frame.covered.begin(), frame.covered.end(), 0);

    draw_corridor(canvas, frame, settings, corridor, view_projection);

    if (highlight) {
        const float focal_px = projection.m[1][1] * static_cast<float>(canvas.height) * 0.5f;
        highlight_lost_pixels(canvas, frame, settings, focal_px);
    }
}

// 縞が出始める距離を数えるための、列ごとの記録。ポスターと巾木で、1 つずつ持つ
// ポスターと巾木までの距離は、画面の列で決まる（column_distance）。だから、真ん中から数えた列ごとに、ピクセルの数と、負けた数を足していく
// Per-column data for measuring the distance where stripes begin. Keep separate data for posters and baseboards.
// The distance to each poster or baseboard depends on the screen column (column_distance). Add the pixel count and the losing pixel count for each column counted from the center.
struct Counts {
    // 真ん中から数えて k 番目の列にある、ピクセルの数（左右の合計）
    // The number of pixels in column k, counted from the center (both sides combined).
    std::vector<int> pixels;  
    std::vector<int> lost;  // そのうち、壁に負けた数 / The number of those pixels that lost to a wall.
};

// 面の番号 id が、数える相手か。is_poster が true ならポスター、false なら巾木
// Whether face ID id is the object to count. If is_poster is true, count posters; otherwise, count baseboards.
bool is_counted(int id, bool is_poster) {
    if (is_poster) {
        return id >= first_poster_id;
    }
    return id == id_left_baseboard || id == id_right_baseboard;
}

// 今のフレームの、ピクセルと、負けたピクセルを、列ごとに足す
// Add this frame's pixel counts and losing pixel counts to each column.
void add_counts(const Canvas& canvas, const Frame& frame, const Settings& settings, float focal_px, bool is_poster, Counts& counts) {
    for (int y = 0; y < canvas.height; y++) {
        for (int x = 0; x < canvas.width; x++) {
            const int k = column_from_center(canvas, x);
            const float distance = column_distance(k, focal_px);
            if (!is_counted(frame.covered[y * canvas.width + x], is_poster) || distance < settings.near_z || distance > settings.far_z) {
                continue;
            }
            counts.pixels[k] += 1;
            if (is_lost_pixel(canvas, frame, settings, focal_px, x, y)) {
                counts.lost[k] += 1;
            }
        }
    }
}

// 設定を、コンソールに出す
// Print the settings to the console.
void print_settings(const Settings& settings) {
    std::printf("near = %g, far = %g, reversed-Z: %s, depth: %s\n",
                static_cast<double>(settings.near_z), static_cast<double>(settings.far_z),
                settings.reversed ? "on" : "off", settings.use_16bit ? "16-bit integer" : "float");
}

// 透視投影の行列で、カメラの正面 distance の点を、w で割ったあとの深度にする。画面に出すのと同じ計算
// Use the perspective projection matrix to find depth after dividing by w for a point at distance distance in front of the camera. This is the same calculation used to draw the scene.
float depth_at(const Mat4& projection, float distance) {
    const Vec4 clip = projection * Vec4{0.0f, 0.0f, distance, 1.0f};
    return clip.z / clip.w;
}

// 深度が float 1 つ分（次に大きい float まで）変わるときの、距離の変化（m）。slope は、距離が 1 変わったときの深度の変わり方
// The change in distance in meters when depth changes by one float step (up to the next float value). slope is the depth change for a distance change of 1.
double float_step(float depth, double slope) {
    return static_cast<double>(std::nextafter(depth, depth + 1.0f) - depth) / slope;
}

// 距離ごとの深度の表を、コンソールに出す。グラフの数字に使う
// depth は、w で割ったあとの深度。このチャンネルの透視投影の行列で、画面に出すのと同じ計算をしている。ふつうの深度と reversed-Z を、並べて出す
// step は、深度が 1 つ分（float なら次の float、16 ビットなら 1/65535）変わるときの、距離の変化。これより近い 2 つの面は、深度では区別できない
// reversed-Z の step は、float に深度を入れられる細かさだけを表している。ファーに近いところでは、行列の掛け算の誤差（距離のおよそ 1000 万分の 1）のほうが大きくなる
// Print a depth table by distance to the console for the graph.
// depth is the value after dividing by w, calculated with the same perspective projection matrix used to draw the scene. Print normal depth and reversed-Z side by side.
// step is the distance change when depth changes by one step (the next float value, or 1/65535 for 16-bit depth). Two faces closer than this cannot be distinguished by depth.
// For reversed-Z, step shows only the precision of storing depth in a float. Near the far plane, matrix multiplication error (about one ten-millionth of the distance) is larger.
void print_depth_table(const Settings& settings, float aspect) {
    Settings normal = settings;
    normal.reversed = false;
    Settings reversed = settings;
    reversed.reversed = true;
    const Mat4 normal_projection = make_projection(normal, aspect);
    const Mat4 reversed_projection = make_projection(reversed, aspect);

    const float distances[16] = {0.01f, 0.02f, 0.05f, 0.1f, 0.2f, 0.5f, 1.0f, 2.0f, 5.0f, 10.0f, 20.0f, 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f};

    std::printf("depth after dividing by w (near = %g, far = %g)\n", static_cast<double>(settings.near_z), static_cast<double>(settings.far_z));
    std::printf("  step = how far apart (in meters) two surfaces must be to get different depth values\n");
    std::printf("                       normal depth                    reversed-Z                16-bit\n");
    std::printf("  distance (m)          depth   step: float (m)          depth   step: float (m)   step (m)\n");
    for (int i = 0; i < 16; i++) {
        const float distance = distances[i];
        const float depth = depth_at(normal_projection, distance);
        const float reversed_depth = depth_at(reversed_projection, distance);

        // 距離が 1 変わったときの深度の変わり方（傾き）。ふつうの深度 f/(f-n) * (1 - n/z) を z で微分した形で、reversed-Z でも大きさは同じ
        // The depth change for a distance change of 1 (the slope). It is the derivative with respect to z of the normal-depth formula f/(f-n) * (1 - n/z), and has the same magnitude for reversed-Z.
        const double n = static_cast<double>(settings.near_z);
        const double f = static_cast<double>(settings.far_z);
        const double z = static_cast<double>(distance);
        const double slope = n * f / ((f - n) * z * z);

        const char* note = "";
        if (distance < settings.near_z) {
            note = "   (nearer than near)";
        } else if (distance > settings.far_z) {
            note = "   (beyond far)";
        }
        std::printf("  %12g   %12.9f   %15.3g   %12.9f   %15.3g   %8.3g%s\n", static_cast<double>(distance),
                    static_cast<double>(depth), float_step(depth, slope), static_cast<double>(reversed_depth), float_step(reversed_depth, slope),
                    (1.0 / 65535.0) / slope, note);
    }
}

// 負けた割合が threshold（%）に初めて届く距離を返す。届かなければ -1。一番近い範囲で、もう届いていたら 0
// distances と percents は、近い順に並んだ、距離の範囲ごとの真ん中の距離と、負けた割合。届いた範囲と、その手前の範囲の間を、距離の対数でまっすぐ結んで、ちょうど届くところを求める
// Return the distance where the losing percentage first reaches threshold (%). Return -1 if it never reaches it, or 0 if it already does in the nearest range.
// distances and percents hold the center distance and losing percentage for each range, sorted by distance. Interpolate linearly in log distance between the range that reached the threshold and the previous range to find where it is reached.
double crossing_distance(const std::vector<double>& distances, const std::vector<double>& percents, double threshold) {
    for (size_t i = 0; i < percents.size(); i++) {
        if (percents[i] < threshold) {
            continue;
        }
        if (i == 0) {
            return 0.0;
        }
        const double t = (threshold - percents[i - 1]) / (percents[i] - percents[i - 1]);
        return distances[i - 1] * std::pow(distances[i] / distances[i - 1], t);
    }
    return -1.0;
}

// 距離の範囲ごとの記録。範囲は、3m から始めて、10 倍で 10 段（1 段が約 1.26 倍）ずつ区切る
// Data for each distance range. Start at 3 m and split the tenfold span into 10 bins, each about 1.26 times wider than the previous one.
const int bin_count = 30;
const double bin_first_edge = 3.0;
const double bin_ratio = 1.2589254;  // 10 の 0.1 乗 / 10 to the power of 0.1.
// ピクセルがこれに満たない範囲は、割合がぶれるので使わない
// Do not use a range with fewer pixels than this, because its percentage would fluctuate too much.
const long long bin_min_pixels = 50;  

struct Bins {
    long long pixels[bin_count];
    long long lost[bin_count];
};

// 列ごとの記録を、距離の範囲ごとにまとめる
// Group the per-column data into distance ranges.
Bins make_bins(const Counts& counts, float focal_px) {
    Bins bins = {};
    for (size_t k = 0; k < counts.pixels.size(); k++) {
        const double distance = static_cast<double>(column_distance(static_cast<int>(k), focal_px));
        const int bin = static_cast<int>(std::floor(std::log(distance / bin_first_edge) / std::log(bin_ratio)));
        if (bin >= 0 && bin < bin_count) {
            bins.pixels[bin] += counts.pixels[k];
            bins.lost[bin] += counts.lost[k];
        }
    }
    return bins;
}

// 負けた割合が 1%・10%・50% に届く距離を、コンソールに出す。name は、数えた相手の名前
// Print the distances where the losing percentage reaches 1%, 10%, and 50%. name is the name of the object being counted.
void print_thresholds(const char* name, const Bins& bins) {
    std::vector<double> centers;
    std::vector<double> percents;
    double nearest = 0.0;  // ピクセルが足りている範囲のうち、一番近いものの手前の端 / The near edge of the closest range with enough pixels.
    for (int bin = 0; bin < bin_count; bin++) {
        if (bins.pixels[bin] < bin_min_pixels) {
            continue;
        }
        const double low = bin_first_edge * std::pow(bin_ratio, bin);
        if (centers.empty()) {
            nearest = low;
        }
        centers.push_back(low * std::sqrt(bin_ratio));
        percents.push_back(100.0 * static_cast<double>(bins.lost[bin]) / static_cast<double>(bins.pixels[bin]));
    }

    const double thresholds[3] = {1.0, 10.0, 50.0};
    const char* meanings[3] = {"the first stripes", "stripes are easy to see", "half is gone"};
    for (int i = 0; i < 3; i++) {
        const double distance = crossing_distance(centers, percents, thresholds[i]);
        if (distance < 0.0) {
            std::printf("  %s, %2.0f%% or more lost (%s): not reached\n", name, thresholds[i], meanings[i]);
        } else if (distance == 0.0) {
            std::printf("  %s, %2.0f%% or more lost (%s): already in the nearest range (from %.1f m)\n", name, thresholds[i], meanings[i], nearest);
        } else {
            std::printf("  %s, %2.0f%% or more lost (%s): from about %.3g m\n", name, thresholds[i], meanings[i], distance);
        }
    }
}

// 数えた結果を、距離の範囲ごとの表にして、コンソールに出す。ポスターと巾木を並べる
// Print the results as a table by distance range, with posters and baseboards side by side.
void print_counts(const Settings& settings, const Counts& poster_counts, const Counts& baseboard_counts, float focal_px) {
    const Bins posters = make_bins(poster_counts, focal_px);
    const Bins baseboards = make_bins(baseboard_counts, focal_px);

    std::printf("pixels that lost to the wall: ");
    print_settings(settings);
    std::printf("  distance (m)        poster pixels   lost   lost %%   baseboard pixels   lost   lost %%\n");
    for (int bin = 0; bin < bin_count; bin++) {
        const double low = bin_first_edge * std::pow(bin_ratio, bin);
        const bool has_poster = posters.pixels[bin] >= bin_min_pixels;
        const bool has_baseboard = baseboards.pixels[bin] >= bin_min_pixels;
        if (!has_poster && !has_baseboard) {
            continue;
        }
        std::printf("  %7.1f - %7.1f", low, low * bin_ratio);
        if (has_poster) {
            std::printf("   %13lld   %5lld   %6.1f", posters.pixels[bin], posters.lost[bin], 100.0 * static_cast<double>(posters.lost[bin]) / static_cast<double>(posters.pixels[bin]));
        } else {
            std::printf("   %13s   %5s   %6s", "-", "-", "-");
        }
        if (has_baseboard) {
            std::printf("   %16lld   %5lld   %6.1f", baseboards.pixels[bin], baseboards.lost[bin], 100.0 * static_cast<double>(baseboards.lost[bin]) / static_cast<double>(baseboards.pixels[bin]));
        } else {
            std::printf("   %16s   %5s   %6s", "-", "-", "-");
        }
        std::printf("\n");
    }
    print_thresholds("poster", posters);
    print_thresholds("baseboard", baseboards);
}

// 今の状態を、画面の下の小さな四角の印で示す。選ばれているものだけ明るい
// 左から順に、ニア 3 つ、ファー 3 つ、Z、B、V、W
// The small squares at the bottom show the current settings. The selected one is brighter. From left to right: the 3 near-plane choices, 3 far-plane choices, Z, B, V, and W.
void draw_marks(Canvas& canvas, int near_index, int far_index, const Settings& settings, bool split, bool highlight) {
    const Color lit = from_hex(0xF0F0F0);
    const Color dim = from_hex(0x40405A);
    const int y = canvas.height - 6;
    for (int k = 0; k < choice_count; k++) {
        fill_rect(canvas, 2 + k * 10, y, 8, 4, (k == near_index) ? lit : dim);
        fill_rect(canvas, 36 + k * 10, y, 8, 4, (k == far_index) ? lit : dim);
    }
    fill_rect(canvas, 70, y, 8, 4, settings.reversed ? lit : dim);
    fill_rect(canvas, 80, y, 8, 4, settings.use_16bit ? lit : dim);
    fill_rect(canvas, 90, y, 8, 4, split ? lit : dim);
    fill_rect(canvas, 100, y, 8, 4, highlight ? lit : dim);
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

    const Corridor corridor = build_corridor();
    const float aspect = static_cast<float>(canvas.width) / static_cast<float>(canvas.height);

    const size_t pixel_count = canvas.pixels.size();
    Frame frame = {std::vector<float>(pixel_count, 1.0f), std::vector<int>(pixel_count, 0), std::vector<int>(pixel_count, 0)};

    // 今の設定。最初は、ニア 0.01・ファー 1000 の、ふつうの float の深度
    // The current settings. Start with normal float depth, a near plane of 0.01, and a far plane of 1000.
    int near_index = 0;
    int far_index = 0;
    bool reversed = false;
    bool use_16bit = false;
    bool split = false;
    bool highlight = false;

    bool paused = false;
    // 止められるように、canvas.time とは別に数える
    // Count separately from canvas.time so the scene can be paused.
    float scene_time = 0.0f;  
    bool was_down[256] = {};

    // 縞が出始める距離を数えている途中か。数えている間は、カメラを 0.1m ずつ動かして、1 フレームごとに数える
    // 数えている間は、設定を変えない（変えると、別の設定の数が混ざるため）
    // Whether a measurement of where stripes begin is in progress. Move the camera by 0.1 m and count once per frame while measuring.
    // Do not change settings during measurement, or counts from different settings would be mixed.
    const int count_steps = 200;
    // 200 回 × 0.1m で、camera_loop と同じ 20m
    // 200 steps × 0.1 m is the same 20 m loop as camera_loop.
    const float count_interval = 0.1f;  
    bool counting = false;
    int count_step = 0;
    Counts poster_counts = {std::vector<int>(canvas.width / 2, 0), std::vector<int>(canvas.width / 2, 0)};
    Counts baseboard_counts = poster_counts;

    std::printf("corridor: %g m wide, %g m high, %g m long. %d posters (%g m wide, %g mm above the wall) and a baseboard on the walls\n",
                static_cast<double>(corridor_half_width * 2.0f), static_cast<double>(ceiling_y - floor_y), static_cast<double>(corridor_length),
                corridor.poster_count, static_cast<double>(poster_width), static_cast<double>(poster_lift * 1000.0f));
    std::printf("1 2 3: near 0.01 / 0.1 / 1   4 5 6: far 1000 / 100 / 50   Z: reversed-Z   B: 16-bit depth   V: side by side   W: show lost pixels\n");
    std::printf("T: depth table   C: count the stripes   Space: pause   R: restart   Esc: quit\n");
    print_settings(Settings{near_choices[near_index], far_choices[far_index], reversed, use_16bit});

    while (canvas.update()) {
        if (canvas.is_key_down(key_escape)) {
            break;
        }

        // 設定の切り替え。切り替えたら、今の状態をコンソールに出す
        // Change a setting. After a change, print the current settings to the console.
        bool changed = false;
        for (int k = 0; k < choice_count; k++) {
            if (key_pressed(canvas, '1' + k, was_down) && !counting) {
                near_index = k;
                changed = true;
            }
            if (key_pressed(canvas, '4' + k, was_down) && !counting) {
                far_index = k;
                changed = true;
            }
        }
        if (key_pressed(canvas, 'Z', was_down) && !counting) {
            reversed = !reversed;
            changed = true;
        }
        if (key_pressed(canvas, 'B', was_down) && !counting) {
            use_16bit = !use_16bit;
            changed = true;
        }
        const Settings settings = {near_choices[near_index], far_choices[far_index], reversed, use_16bit};
        if (changed) {
            print_settings(settings);
            if (reversed && use_16bit) {
                std::printf("  note: reversed-Z does not help an integer depth buffer (the steps are the same size everywhere)\n");
            }
        }

        if (key_pressed(canvas, 'V', was_down)) {
            split = !split;
            std::printf("side by side: %s (both halves show the left half of the corridor. left: normal depth, right: reversed-Z)\n", split ? "on" : "off");
        }
        if (key_pressed(canvas, 'W', was_down)) {
            highlight = !highlight;
            std::printf("show lost pixels: %s (green: the poster and baseboard pixels that lost to the wall)\n", highlight ? "on" : "off");
        }
        if (key_pressed(canvas, 'T', was_down)) {
            print_depth_table(settings, aspect);
        }
        if (key_pressed(canvas, 'C', was_down) && !counting) {
            // 数えるのは、今の設定で。一時停止していても、最初から数える
            // Measure using the current settings. Start from the beginning even when paused.
            counting = true;
            count_step = 0;
            std::fill(poster_counts.pixels.begin(), poster_counts.pixels.end(), 0);
            std::fill(poster_counts.lost.begin(), poster_counts.lost.end(), 0);
            std::fill(baseboard_counts.pixels.begin(), baseboard_counts.pixels.end(), 0);
            std::fill(baseboard_counts.lost.begin(), baseboard_counts.lost.end(), 0);
            std::printf("counting: ");
            print_settings(settings);
        }
        if (key_pressed(canvas, key_space, was_down)) {
            paused = !paused;
            std::printf("paused: %s\n", paused ? "yes" : "no");
        }
        if (key_pressed(canvas, 'R', was_down)) {
            scene_time = 0.0f;
        }
        if (!paused && !counting) {
            scene_time += canvas.delta_time;
        }

        // カメラの位置。数えている間は、数えるための位置。ふだんは、一定の速さで進み、camera_loop まで来たら最初に戻る
        // Camera position. During measurement, use the position for the current step. Otherwise, move at a constant speed and return to the start at camera_loop.
        float camera_z = std::fmod(scene_time * camera_speed, camera_loop);
        if (counting) {
            camera_z = static_cast<float>(count_step) * count_interval;
        }

        if (split && !counting) {
            // 左右に並べる。同じカメラで、ふつうの深度と reversed-Z を続けて描く
            // 左右で同じ壁を比べるために、どちらも廊下の左半分だけを使う。左半分にはふつうの深度の左半分、右半分には reversed-Z の左半分を置く
            // Show both views side by side. Use the same camera and draw normal depth and reversed-Z in sequence.
            // Use only the left half of the hallway in both views so the same wall can be compared. Show the left half with normal depth on the left and the same half with reversed-Z on the right.
            Settings left = settings;
            left.reversed = false;
            Settings right = settings;
            right.reversed = true;

            render_scene(canvas, frame, left, corridor, camera_z, highlight);
            const std::vector<Color> left_image = canvas.pixels;
            render_scene(canvas, frame, right, corridor, camera_z, highlight);
            const std::vector<Color> right_image = canvas.pixels;
            const int half = canvas.width / 2;
            for (int y = 0; y < canvas.height; y++) {
                for (int x = 0; x < half; x++) {
                    canvas.pixels[y * canvas.width + x] = left_image[y * canvas.width + x];
                    canvas.pixels[y * canvas.width + half + x] = right_image[y * canvas.width + x];
                }
            }
            fill_rect(canvas, half, 0, 1, canvas.height, from_hex(0xF0F0F0));
            // 左は reversed-Z ではない
            // The left side does not use reversed-Z.
            fill_rect(canvas, 2, 2, 8, 4, from_hex(0x40405A));  
            // 右は reversed-Z
            // The right side uses reversed-Z.
            fill_rect(canvas, half + 3, 2, 8, 4, from_hex(0xF0F0F0));  
        } else {
            render_scene(canvas, frame, settings, corridor, camera_z, highlight);
        }

        if (counting) {
            const Mat4 projection = make_projection(settings, aspect);
            const float focal_px = projection.m[1][1] * static_cast<float>(canvas.height) * 0.5f;
            add_counts(canvas, frame, settings, focal_px, true, poster_counts);
            add_counts(canvas, frame, settings, focal_px, false, baseboard_counts);
            count_step++;
            if (count_step >= count_steps) {
                counting = false;
                print_counts(settings, poster_counts, baseboard_counts, focal_px);
            }
        }

        draw_marks(canvas, near_index, far_index, settings, split, highlight);
        canvas.present();
    }
}
