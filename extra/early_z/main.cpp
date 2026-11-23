// 番外編「Early-Z とその敵」の実験用プログラム
// ラスタライザー編 #08 の深度バッファの立方体を、奥に向かって 10 個並べて回す
// ピクセルごとの仕事の順番をモードで切り替えながら、色の計算（shade）を呼んだ回数を数える
// shade は、ゲームのピクセルシェーダーの代わり。重い計算のふりをして、画面の上を動く光を足し算している
//
// 操作
//   1 … Early-Z あり。奥から手前の順に描く
//   2 … Early-Z あり。手前から奥の順に描く
//   3 … 深度を書き換えるシェーダー（手前から奥）。色の計算の中で深度が決まるので、先に比べられない
//   4 … discard するシェーダー（手前から奥）。この実験では、一番厳しい場合として Early-Z を切る
//   5 … Zプリパス。先に深度だけを全部描き、深度がちょうど同じピクセルだけ色を計算する（奥から手前）
//   6 … Early-Z なし。手前から奥（2 と比べるための基準。ふつうのシェーダーなので、絵は 2 と同じ）
//   7 … discard するシェーダー。深度は先に比べるだけで、書くのは色の計算のあと（手前から奥）
//   O     … 描く順番を逆にする
//   V     … 表示の切り替え（ふつうの絵 → 色を計算した回数 → 左右に並べる）
//   L     … shade の重さを変える（光の数を、重い 128 個 → 軽い 4 個 → ふつう 32 個 の順に切り替える）
//   P     … 今のフレームの数字を、コンソールに出す
//   Space … 止める、動かす
//   R     … 時間を 0 に戻す
//   Esc   … 終わる
// モードを切り替えたときも、そのフレームの数字をコンソールに出す
// 画面の下の小さな四角の印は、今のモード（明るいのが選ばれている）。色を計算した回数の絵では、右下に色の凡例が出る
// 画面の上の太い棒は、1フレームで色を計算した回数の合計（1ピクセルが 500 回ぶん）。Zプリパスのときだけ、その下に細い棒が出る
// Experimental program for the extra episode “Early-Z and Its Enemies.”
// Draw and rotate 10 depth-buffer cubes from Rasterizer #08, arranged one behind another.
// Switch the order of per-pixel work by mode and count how many times shade is called.
// shade stands in for a game pixel shader. It simulates expensive work by adding the brightness of moving lights on the screen.
// 
// Controls
// 1 ... Early-Z on; draw from back to front.
// 2 ... Early-Z on; draw from front to back.
// 3 ... Depth-writing shader, front to back. Depth is not known until shading finishes, so it cannot be tested first.
// 4 ... Discard shader, front to back. This experiment disables Early-Z as the worst case.
// 5 ... Z prepass. Draw all depths first, then shade only pixels whose depth matches exactly (back to front).
// 6 ... Early-Z off, front to back. Baseline for comparison with 2; the regular shader makes the same image as 2.
// 7 ... Discard shader. Test depth first, but write it only after shading (front to back).
// O ... Reverse the drawing order.
// V ... Change the view (normal image, shade-call count, side-by-side).
// L ... Change shade workload, cycling through 128 heavy, 4 light, and 32 normal lights.
// P ... Print the current frame counts to the console.
// Space ... Pause or resume.
// R ... Reset time to 0.
// Esc ... Exit.
// Print the frame counts to the console when the mode changes too.
// The small squares at the bottom show the current mode; the selected one is brighter. In the shade-call view, the color legend appears at the bottom right.
// The thick bar at the top shows the total shade calls in one frame (one pixel represents 500 calls). Only in Z-prepass mode, a thin bar appears below it.

#include <algorithm>
#include <chrono>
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

// 2つの色を混ぜる。t が 0 なら a、1 なら b。t は 0〜1 で使う
// Mix two colors. Use t from 0 to 1: t = 0 gives a, and t = 1 gives b.
Color mix_color(Color a, Color b, float t) {
    const float r = static_cast<float>(a.r) + (static_cast<float>(b.r) - static_cast<float>(a.r)) * t;
    const float g = static_cast<float>(a.g) + (static_cast<float>(b.g) - static_cast<float>(a.g)) * t;
    const float bl = static_cast<float>(a.b) + (static_cast<float>(b.b) - static_cast<float>(a.b)) * t;
    return Color{
        static_cast<uint8_t>(r + 0.5f),
        static_cast<uint8_t>(g + 0.5f),
        static_cast<uint8_t>(bl + 0.5f),
    };
}

// 四角形（x, y から幅 w、高さ h）を color で塗る。印やグラフを描くための道具
// Fill a rectangle from (x, y) with width w and height h in color; used behind markers and graphs.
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

// 大きさを s 倍にする行列
// A matrix that scales by s.
Mat4 scale(float s) {
    Mat4 r = identity();
    r.m[0][0] = s;
    r.m[1][1] = s;
    r.m[2][2] = s;
    return r;
}

// y 軸のまわりに angle だけ回す行列。angle はラジアン
// Rotation matrix around the y axis by angle radians.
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

// x 軸のまわりに angle だけ回す行列。angle はラジアン
// Rotation matrix around the x axis by angle radians.
Mat4 rotate_x(float angle) {
    const float c = std::cos(angle);
    const float s = std::sin(angle);
    return Mat4{{
        {1.0f, 0.0f, 0.0f, 0.0f},
        {0.0f, c, -s, 0.0f},
        {0.0f, s, c, 0.0f},
        {0.0f, 0.0f, 0.0f, 1.0f},
    }};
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
// カメラの後ろ（w が 0 以下）の点は、ここでは正しく扱えない。この場面では、立方体がカメラの後ろに回らない
// Divide by w and convert to screen pixel coordinates and depth. Same as #08. / Points behind the camera (w <= 0) are not handled correctly here; the cubes do not move behind the camera in this scene.
Vec3 to_screen(const Canvas& canvas, Vec4 clip) {
    const float nx = clip.x / clip.w;
    const float ny = clip.y / clip.w;
    const float depth = clip.z / clip.w;

    const float sx = (nx + 1.0f) * 0.5f * static_cast<float>(canvas.width);
    const float sy = (1.0f - ny) * 0.5f * static_cast<float>(canvas.height);
    return Vec3{sx, sy, depth};
}

// 立方体の8つの角。中心が原点で、1辺の長さは 2。#08 と同じ
// The cube's eight corners, centered at the origin with side length 2. Same as #08.
const Vec3 cube[8] = {
    // 手前の4つ（z が -1）
    // The four front vertices (z = -1).
    {-1.0f, -1.0f, -1.0f}, {1.0f, -1.0f, -1.0f}, {1.0f, 1.0f, -1.0f}, {-1.0f, 1.0f, -1.0f},  
    // 奥の4つ（z が 1）
    // The four back vertices (z = 1).
    {-1.0f, -1.0f, 1.0f}, {1.0f, -1.0f, 1.0f}, {1.0f, 1.0f, 1.0f}, {-1.0f, 1.0f, 1.0f},  
};

// 面。角の番号を3つ組にして、12個の三角形を並べる。どの三角形も、外から見て時計回り。#08 と同じ
// Faces as triples of corner indices, defining 12 triangles. Each triangle is clockwise when viewed from outside. Same as #08.
const int triangles[12][3] = {
    {3, 2, 1}, {3, 1, 0},  // 手前の面（z が -1） / Front face (z = -1).
    {6, 7, 4}, {6, 4, 5},  // 奥の面（z が 1） / Back face (z = 1).
    {7, 3, 0}, {7, 0, 4},  // 左の面（x が -1） / Left face (x = -1).
    {2, 6, 5}, {2, 5, 1},  // 右の面（x が 1） / Right face (x = 1).
    {5, 4, 0}, {5, 0, 1},  // 下の面（y が -1） / Bottom face (y = -1).
    {7, 6, 2}, {7, 2, 3},  // 上の面（y が 1） / Top face (y = 1).
};

// 面ごとの明るさ。並びは triangles と同じ（手前、奥、左、右、下、上）。#08 と同じ
// Brightness per face, in the same order as triangles (front, back, left, right, bottom, top). Same as #08.
const float face_brightness[6] = {0.85f, 0.75f, 0.5f, 0.6f, 0.4f, 1.0f};

// 実験の場面
// 視野角を狭く（望遠）して、カメラを遠くに置く。#08 の 50 度だと、遠近法で奥の立方体が手前の 1/7 ほどの大きさに縮んで、
// 重なる面積が足りなくなる（モード 1 の色の計算の回数が、モード 2 の 1.7 倍にしかならない）
// 縮み方がゆるいほど、奥の立方体も手前と同じくらい塗られて、重なりが増える（10 度で 2.7 倍）
// Experiment scene. / Narrow the field of view (telephoto) and move the camera farther away. With #08's 50 degrees, perspective shrinks the far cube to about 1/7 the size of the nearest one, / leaving too little overlap (mode 1 makes only 1.7 times as many shade calls as mode 2). / The less the cubes shrink, the more the far cubes cover pixels like the near ones, increasing overlap (2.7 times at 10 degrees).
const int cube_count = 10;
const float fov_y_degrees = 10.0f;
const float cube_size = 0.6f;  // 立方体の辺の長さの半分。10 個とも同じ大きさ / Half the cube side length. All 10 cubes are the same size.
const float first_distance = 16.0f;  // 一番手前の立方体の中心の、カメラからの距離 / Camera distance to the center of the nearest cube.
// 次の立方体までの距離。回っている立方体どうしが、ぶつからない間隔
// Distance to the next cube. Keep enough space so rotating cubes do not collide.
const float distance_step = 2.1f;  
const float row_shift_x = 0.30f;  // 1つ奥へ進むごとに、右へずらす量 / Horizontal offset added for each step farther back.
const float row_shift_y = 0.17f;  // 1つ奥へ進むごとに、上へずらす量 / Vertical offset added for each step farther back.
// 何番目の立方体を、画面の真ん中の線の上に置くか（0 が一番手前）
// Which cube is centered on the screen's middle line (0 is nearest).
const float row_center = 2.0f;  

// shade が計算する光の数。ピクセルごとに全部の光を計算するので、増やすほど shade が重くなる
// ゲームでは、光・テクスチャ・影などで、1ピクセルに何百もの計算をすることがある。その代わり
// L キーで、軽い・ふつう・重いの3段階に切り替える。光の数を変えても、絵の明るさはほぼ変わらない（1つあたりを弱くしてある）
// 変わるのは、shade にかかる時間だけ
// Number of lights shade computes. It checks every light per pixel, so more lights make shade more expensive. / Games may perform hundreds of per-pixel calculations for lights, textures, and shadows. / L cycles light count through light, normal, and heavy. Brightness barely changes because each light is dimmed. / Only shade time changes.
const int max_light_count = 128;
const int weight_count = 3;
const int light_counts[weight_count] = {4, 32, max_light_count};
const char* const weight_names[weight_count] = {"light", "medium", "heavy"};
const float light_falloff = 0.002f;  // 大きいほど、光が届く範囲が狭くなる / A larger value makes the light reach a shorter distance.

// discard するシェーダーの穴の大きさ。立方体の画面の上での大きさ（半分）に対する割合
// Hole size for the discard shader, as a fraction of the cube's projected half-size.
const float hole_ratio = 0.55f;

// 深度を書き換えるシェーダーの、でこぼこの細かさと高さ
// 高さは、深度を 1 から引いた値（奥ほど小さい）に対する割合。距離の数 % ぶん、手前や奥へずらすのと同じ
// Bump detail and height for the depth-writing shader. / Height is relative to 1 minus depth (smaller farther away), equivalent to shifting by a few percent of the distance.
const float bump_frequency = 0.45f;
const float bump_height = 0.04f;

// シェーダーの種類。plain は、色を決めるだけ
// depth_offset は、色を計算する中で、深度も決め直す。discard は、色を計算したあとで、ピクセルを捨てるかどうかを決める
// Shader type. plain only sets the color. depth_offset also changes depth while shading. discard decides after shading whether to discard the pixel.
enum class Shader {
    plain,
    depth_offset,
    discard,
};

// ピクセルごとの仕事の順番
// Order of per-pixel work.
enum class Pipeline {
    early_z,  // 深度を比べる → 色を計算（shade）→ 書く。比べて落ちたら、色は計算しない / Depth test → shade → write. If the test fails, skip shading.
    late_z,  // 色を計算（shade）→ 深度を比べる → 書く。Early-Z なしの順番 / Shade → depth test → write. The order without Early-Z.
    // 深度を比べるだけ → 色を計算（shade）→ 捨てられなければ、深度と色を書く
    // Depth test only → shade → if not discarded, write depth and color.
    early_test_late_write,  
    depth_only,  // Zプリパスの1回目。色は計算せずに、深度だけを書く / First Z-prepass: write depth only, without shading.
    // Zプリパスの2回目。深度がちょうど同じピクセルだけ、色を計算して書く
    // Second Z-prepass: shade and write only pixels whose depth exactly matches.
    equal_depth,  
};

// 実験のモード1つぶん
// One experiment mode.
struct Mode {
    const char* name;
    // true なら、手前の立方体から順に描く。false なら、奥から
    // If true, draw cubes from nearest to farthest; otherwise, draw from farthest to nearest.
    bool front_to_back;  
    Shader shader;
    Pipeline pipeline;
    // true なら、まず depth_only で全部描いてから、pipeline で描き直す
    // If true, draw all cubes with depth_only first, then draw them again with the pipeline.
    bool z_prepass;  
};

const int mode_count = 7;
const Mode modes[mode_count] = {
    {"Early-Z, far to near", false, Shader::plain, Pipeline::early_z, false},
    {"Early-Z, near to far", true, Shader::plain, Pipeline::early_z, false},
    {"depth-writing shader, near to far", true, Shader::depth_offset, Pipeline::late_z, false},
    {"discard shader, near to far (the strictest case: Early-Z off)", true, Shader::discard, Pipeline::late_z, false},
    {"Z pre-pass, far to near", false, Shader::plain, Pipeline::equal_depth, true},
    {"no Early-Z, near to far", true, Shader::plain, Pipeline::late_z, false},
    {"discard shader, depth test early and depth write late, near to far", true, Shader::discard, Pipeline::early_test_late_write, false},
};

// 1つの面を塗るときの設定。三角形ごとに決まる
// Settings for filling one face. Set per triangle.
struct Surface {
    Color color;  // 面の色。面の明るさまで入っている / Face color, including its brightness.
    Vec2 center;  // 立方体の中心の、画面の上の位置。穴やでこぼこの中心にする / Cube center in screen coordinates; center the hole or bump here.
    float radius;  // 立方体の、画面の上での大きさ（半分）。ピクセルの単位 / Cube's projected half-size in pixels.
    Shader shader;
};

// 色の計算（shade）の結果。ピクセルシェーダーが返すもの
// Result of shading, returned by the pixel shader.
struct ShadeResult {
    Color color;
    // 深度を書き換えるシェーダーだけが、変える。ほかは、渡された深度のまま
    // Only the depth-writing shader changes this value; other shaders keep the supplied depth.
    float depth;  
    bool discard;  // true なら、このピクセルを捨てる / If true, discard this pixel.
};

// 1フレームの仕事と、その数え方
// Per-frame work and how it is counted.
struct Frame {
    // 深度バッファ。canvas.pixels と同じ並び
    // The depth buffer, in the same order as canvas.pixels.
    std::vector<float> depth_buffer;  
    // ピクセルごとに、shade を呼んだ回数。canvas.pixels と同じ並び
    // Shade calls per pixel, laid out like canvas.pixels.
    std::vector<int> shade_count;  
    int shade_total;  // shade を呼んだ回数の合計 / Total number of shade calls.
    // 三角形の中と判定されて、ピクセルごとの仕事に回ってきた数。パスが2回あれば、2回ぶん
    // Pixels classified inside triangles and sent to per-pixel work; count twice if there are two passes.
    int fragment_total;  
    int depth_only_total;  // そのうち、Zプリパスの1回目（深度だけ書く）の数 / Of those, the first Z-prepass calls that only write depth.
    int light_count;  // 今、shade が計算する光の数 / Number of lights shade computes now.
    Vec2 lights[max_light_count];  // 光の位置。画面の上を動く / Light position, moving across the screen.
};

// 色の計算。ゲームのピクセルシェーダーの代わり
// 画面の上を動く光 frame.light_count 個ぶんの明るさを足し算して、面の色を明るくする。ピクセルごとに全部の光を調べるので、重い
// Color calculation, standing in for a game's pixel shader. / Add contributions from frame.light_count lights moving across the screen to brighten the surface. Checking every light per pixel is expensive.
ShadeResult shade(const Frame& frame, const Surface& surface, int x, int y, float depth) {
    const float px = static_cast<float>(x) + 0.5f;
    const float py = static_cast<float>(y) + 0.5f;

    // 光に近いほど明るい。光までの距離の2乗が大きいほど、足される量が小さくなる
    // Brighter near a light. The contribution decreases as the squared distance to the light increases.
    float glow = 0.0f;
    for (int i = 0; i < frame.light_count; i++) {
        const float dx = px - frame.lights[i].x;
        const float dy = py - frame.lights[i].y;
        glow += 1.0f / (1.0f + (dx * dx + dy * dy) * light_falloff);
    }
    const float brightness = 0.6f + 0.4f * std::min(glow * (12.0f / static_cast<float>(frame.light_count)), 1.0f);

    ShadeResult result = {scale_color(surface.color, brightness), depth, false};

    // 立方体の中心から、このピクセルまでの距離の2乗
    // Squared distance from the cube center to this pixel.
    const float cx = px - surface.center.x;
    const float cy = py - surface.center.y;
    const float distance_squared = cx * cx + cy * cy;

    if (surface.shader == Shader::depth_offset) {
        // 中心のまわりに波打つ、でこぼこ。凸のところほど手前、凹のところほど奥にずらす
        // 色の計算の中で、深度を決め直している。だから、色を計算し終わるまで、このピクセルの深度が分からない
        // Wavy bumps around the center. Raise bumps toward the camera and lower dents away from it. / This shader also changes depth while calculating color, so depth is unknown until shading finishes.
        const float bump = std::sin(std::sqrt(distance_squared) * bump_frequency);
        // でこぼこに見えるよう、凹を少し暗くする
        // Darken dents slightly to make the bumps visible.
        result.color = scale_color(result.color, 0.85f + 0.15f * bump);  
        result.depth = depth - (1.0f - depth) * bump_height * bump;
    } else if (surface.shader == Shader::discard) {
        // 中心に丸い穴をあける。色を計算したあとで、このピクセルを残すかどうかが決まる（葉っぱのくり抜きと同じ形）
        // A round hole in the center. Whether to keep a pixel is decided after shading (like a cutout leaf texture).
        const float hole_radius = surface.radius * hole_ratio;
        if (distance_squared < hole_radius * hole_radius) {
            result.discard = true;
        }
    }
    return result;
}

// shade を呼んで、呼んだ回数を数える。ピクセルごとの数の表と、1フレームの合計に足す
// Call shade, count the call, and add it to the per-pixel count map and frame total.
ShadeResult call_shade(Frame& frame, const Surface& surface, int x, int y, int index, float depth) {
    frame.shade_count[index] += 1;
    frame.shade_total += 1;
    return shade(frame, surface, x, y, depth);
}

// 1ピクセルぶんの仕事。depth は、三角形から求めた、このピクセルの深度
// pipeline によって、深度を比べる、色を計算する、書く、の順番が変わる
// Work for one pixel. depth is the value calculated from the triangle. / The pipeline determines the order of depth testing, shading, and writing.
void draw_pixel(Canvas& canvas, Frame& frame, int x, int y, float depth, const Surface& surface, Pipeline pipeline) {
    const int index = y * canvas.width + x;
    frame.fragment_total += 1;

    switch (pipeline) {
        case Pipeline::early_z: {
            // Early-Z：先に深度を比べる。落ちたら、重い色の計算はしない
            // Early-Z: test depth first. If it fails, skip the expensive color calculation.
            if (depth < frame.depth_buffer[index]) {
                frame.depth_buffer[index] = depth;
                const ShadeResult result = call_shade(frame, surface, x, y, index, depth);
                canvas.pixels[index] = result.color;
            }
            break;
        }
        case Pipeline::late_z: {
            // 後で比べる：先に色を計算する。深度を書き換えるシェーダーは、計算し終わるまで深度が決まらないので、この順番にするしかない
            // discard するシェーダーも、計算し終わるまで、残るかどうかが決まらない。この実験では、一番厳しい場合として、この順番にする
            // Late test: shade first. A depth-writing shader does not know depth until shading finishes, so it must use this order. / A discard shader also cannot know whether to keep the pixel until shading finishes; this experiment uses this order as its worst case.
            const ShadeResult result = call_shade(frame, surface, x, y, index, depth);
            if (result.discard) {
                break;
            }
            if (result.depth < frame.depth_buffer[index]) {
                frame.depth_buffer[index] = result.depth;
                canvas.pixels[index] = result.color;
            }
            break;
        }
        case Pipeline::early_test_late_write: {
            // 深度を比べるのは先にして、落ちたら色は計算しない。ただし、深度を書くのは色の計算のあと
            // 捨てられるピクセルが、深度を書いてしまうと、その奥のものが消えるため
            // Test depth first and skip shading on failure, but write depth only after shading. / Otherwise, a pixel later discarded could write depth and hide objects behind it.
            if (depth >= frame.depth_buffer[index]) {
                break;
            }
            const ShadeResult result = call_shade(frame, surface, x, y, index, depth);
            if (result.discard) {
                break;
            }
            frame.depth_buffer[index] = depth;
            canvas.pixels[index] = result.color;
            break;
        }
        case Pipeline::depth_only: {
            // Zプリパスの1回目：色は計算しない。深度だけを書く
            // First Z-prepass: skip shading and write depth only.
            frame.depth_only_total += 1;
            if (depth < frame.depth_buffer[index]) {
                frame.depth_buffer[index] = depth;
            }
            break;
        }
        case Pipeline::equal_depth: {
            // Zプリパスの2回目：1回目に書いた深度と、ちょうど同じピクセルだけが、一番手前の面
            // 1回目と同じ式で求めた深度なので、値がぴったり同じになる。奥の面は、深度が大きいので落ちる
            // Second Z-prepass: only pixels with exactly the same depth as the first pass's nearest surface pass. / The same equation gives an exactly matching value; farther surfaces have greater depth and fail.
            if (depth == frame.depth_buffer[index]) {
                const ShadeResult result = call_shade(frame, surface, x, y, index, depth);
                canvas.pixels[index] = result.color;
            }
            break;
        }
    }
}

// a, b, c を頂点とする三角形の中を塗る。#08 の fill_triangle と同じ作りで、深度テストの部分だけ draw_pixel に移した
// 頂点の x, y は画面のピクセルの位置で、z は w で割ったあとの深度（0 が手前、1 が奥）
// Fill the triangle abc, like fill_triangle in #08, but move the depth test into draw_pixel. / x and y are screen pixel positions; z is depth after dividing by w (0 near, 1 far).
void fill_triangle(Canvas& canvas, Frame& frame, Vec3 a, Vec3 b, Vec3 c, const Surface& surface, Pipeline pipeline) {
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
                const float depth = w0 * a.z + w1 * b.z + w2 * c.z;

                draw_pixel(canvas, frame, x, y, depth, surface, pipeline);
            }
        }
    }
}

// 立方体の12個の三角形を塗る。裏を向いた三角形は、塗らずに捨てる。#08 の draw_cube と同じ作り
// mvp は、立方体自身の動きと透視投影を掛け合わせた行列。surface の color に、立方体の色を入れておく
// Fill the cube's 12 triangles, skipping back-facing ones, as in draw_cube in #08. / mvp combines the cube's own transform and perspective projection. Set the cube color in surface.color.
void draw_cube(Canvas& canvas, Frame& frame, const Mat4& mvp, const Surface& surface, Pipeline pipeline) {
    Vec3 screen[8] = {};
    for (int i = 0; i < 8; i++) {
        const Vec4 clip = mvp * Vec4{cube[i].x, cube[i].y, cube[i].z, 1.0f};
        screen[i] = to_screen(canvas, clip);
    }

    for (int i = 0; i < 12; i++) {
        const Vec3 a = screen[triangles[i][0]];
        const Vec3 b = screen[triangles[i][1]];
        const Vec3 c = screen[triangles[i][2]];

        // 画面の上で反時計回りなら、裏を向いている。塗る前に捨てる
        // Counterclockwise on screen means back-facing; discard before filling.
        if (edge_function(to_vec2(a), to_vec2(b), to_vec2(c)) <= 0.0f) {
            continue;
        }

        Surface face = surface;
        face.color = scale_color(surface.color, face_brightness[i / 2]);
        fill_triangle(canvas, frame, a, b, c, face, pipeline);
    }
}

// i 番目の立方体の中心。カメラの正面に、奥へ向かって並べる
// 奥へ行くほど、右上へ少しずつずらしていく。ずらさないと、一番手前の立方体が奥のものを全部隠して、10 個あることが見えない
// row_center 番目の立方体が、画面の真ん中の線の上に来る
// Center of cube i, arranged in front of the camera at increasing depth. / Offset each farther cube slightly up and right; otherwise the nearest hides all the others. / Place row_center on the screen's middle line.
Vec3 cube_position(int i) {
    const float k = static_cast<float>(i);
    const float from_center = k - row_center;
    return Vec3{
        from_center * row_shift_x,
        from_center * row_shift_y,
        first_distance + k * distance_step,
    };
}

// i 番目の立方体の色。同じ色の系統で、奥へ行くほど少しずつ変える（手前がピンク、奥が青紫）
// Color of cube i, varied gradually within one color family from pink in front to blue-violet in back.
Color cube_color(int i) {
    const float t = static_cast<float>(i) / static_cast<float>(cube_count - 1);
    return mix_color(from_hex(0xFFA0D8), from_hex(0x7060FF), t);
}

// 画面の上を動く光の位置を決める。time が同じなら、いつも同じ位置になる
// Set the moving light position. The same time always gives the same position.
void move_lights(const Canvas& canvas, Frame& frame, float time) {
    for (int i = 0; i < max_light_count; i++) {
        const float k = static_cast<float>(i);
        frame.lights[i].x = static_cast<float>(canvas.width) * (0.5f + 0.5f * std::sin(time * 0.5f + k * 1.7f));
        frame.lights[i].y = static_cast<float>(canvas.height) * (0.5f + 0.5f * std::sin(time * 0.7f + k * 2.3f));
    }
}

// 10 個の立方体を、mode の順番で描く。pipeline は、ピクセルごとの仕事の順番
// Draw 10 cubes in mode order. pipeline is the order of per-pixel work.
void draw_cubes(Canvas& canvas, Frame& frame, const Mat4& projection, const Mode& mode, Pipeline pipeline, float time) {
    // 立方体の画面の上での大きさ（半分、ピクセル）を求めるための値。透視投影の f に、画面の高さの半分を掛けたもの
    // Value for calculating the cube's projected half-size in pixels: perspective f times half the screen height.
    const float focal_px = projection.m[1][1] * static_cast<float>(canvas.height) * 0.5f;

    for (int k = 0; k < cube_count; k++) {
        // 0 番が一番手前。手前から描くなら 0, 1, 2, ...、奥から描くなら 9, 8, 7, ...
        // Cube 0 is nearest. Draw 0, 1, 2, ... front to back, or 9, 8, 7, ... back to front.
        const int i = mode.front_to_back ? k : cube_count - 1 - k;

        const Vec3 position = cube_position(i);
        // 立方体ごとに、回り始めの角度をずらす。全部が同じ向きで回ると、見分けがつかない
        // Offset each cube's initial rotation so they do not all rotate in the same orientation.
        const Mat4 spin = rotate_y(time * 0.9f + static_cast<float>(i) * 0.5f) * rotate_x(time * 0.6f + static_cast<float>(i) * 0.4f);
        const Mat4 model = translate(position.x, position.y, position.z) * spin * scale(cube_size);

        // 中心の画面の上の位置は、回さずに、中心の点だけを投影すれば分かる
        // Project only the center point to find its screen position; do not rotate it.
        const Vec3 center = to_screen(canvas, projection * Vec4{position.x, position.y, position.z, 1.0f});
        const Surface surface = {
            cube_color(i),
            Vec2{center.x, center.y},
            cube_size * focal_px / position.z,
            mode.shader,
        };
        draw_cube(canvas, frame, projection * model, surface, pipeline);
    }
}

// 1フレームぶんの場面を描く。絵、深度バッファ、数えた回数を消してから、mode のとおりに描く
// Draw one frame: clear the image, depth buffer, and counters, then draw in mode order.
void draw_scene(Canvas& canvas, Frame& frame, const Mat4& projection, const Mode& mode, Color background, float time) {
    std::fill(canvas.pixels.begin(), canvas.pixels.end(), background);
    std::fill(frame.depth_buffer.begin(), frame.depth_buffer.end(), 1.0f);
    std::fill(frame.shade_count.begin(), frame.shade_count.end(), 0);
    frame.shade_total = 0;
    frame.fragment_total = 0;
    frame.depth_only_total = 0;
    move_lights(canvas, frame, time);

    // Zプリパスは、同じ立方体を2回描く。1回目は深度だけ、2回目は色
    // Z-prepass draws each cube twice: depth only first, then color.
    if (mode.z_prepass) {
        draw_cubes(canvas, frame, projection, mode, Pipeline::depth_only, time);
    }
    draw_cubes(canvas, frame, projection, mode, mode.pipeline, time);
}

// 色を計算した回数を、色にする。0 回は背景
// 青・緑・黄・赤の4色。回数が増えるほど明るくなるのは、青 → 緑 → 黄まで
// 赤を明るくすると黄と見分けがつかなくなるので、赤だけは暗く濃くしてある。色覚の違いで見え方が変わっても、4つが区別できるように選んだ
// Map shade-call counts to colors; zero means background. / Use blue, green, yellow, and red. Brightness increases through blue, green, and yellow. / Keep red dark and saturated so it remains distinct from yellow. The four colors were chosen to remain distinguishable across color-vision differences.
Color count_color(int count, Color background) {
    switch (count) {
        case 0:
            return background;
        case 1:
            return from_hex(0x2A3FE8);  // 青 / Blue.
        case 2:
            return from_hex(0x50D890);  // 緑 / Green.
        case 3:
            return from_hex(0xFFEC48);  // 黄 / Yellow.
        default:
            return from_hex(0xD01810);  // 赤（4回以上） / Red (4 or more).
    }
}

// 色を計算した回数の絵を作る。canvas.pixels と同じ並び
// Create an image of shade-call counts, laid out like canvas.pixels.
std::vector<Color> make_count_image(const Canvas& canvas, const Frame& frame, Color background) {
    std::vector<Color> image(canvas.pixels.size());
    for (size_t i = 0; i < image.size(); i++) {
        image[i] = count_color(frame.shade_count[i], background);
    }
    return image;
}

// 絵を縦横半分に縮めて、canvas の (dest_x, dest_y) から置く。1つおきのピクセルを取り出すだけ
// 数の絵は、色を混ぜると別の回数の色になってしまうので、平均は取らない
// Shrink the image to half width and height and place it at canvas (dest_x, dest_y), taking every other pixel. / Do not average count pixels; mixing them would produce a color for a different count.
void paste_half(Canvas& canvas, const std::vector<Color>& image, int dest_x, int dest_y) {
    for (int y = 0; y < canvas.height / 2; y++) {
        for (int x = 0; x < canvas.width / 2; x++) {
            set_pixel(canvas, dest_x + x, dest_y + y, image[y * 2 * canvas.width + x * 2]);
        }
    }
}

// 四角形のふちを描く。左右に並べたときの、それぞれの画面の範囲を示す
// Draw a rectangle outline showing each view's screen bounds when shown side by side.
void draw_frame(Canvas& canvas, int x, int y, int w, int h, Color color) {
    fill_rect(canvas, x, y, w, 1, color);
    fill_rect(canvas, x, y + h - 1, w, 1, color);
    fill_rect(canvas, x, y, 1, h, color);
    fill_rect(canvas, x + w - 1, y, 1, h, color);
}

// 今のモードを、四角の印で示す。選ばれているモードだけ明るい。左から順に、モード 1〜7
// Show the current mode with square markers; only the selected one is bright. Modes 1–7 run left to right.
void draw_mode_indicator(Canvas& canvas, int x, int y, int mode_number) {
    for (int k = 0; k < mode_count; k++) {
        const Color color = (k + 1 == mode_number) ? from_hex(0xF0F0F0) : from_hex(0x40405A);
        fill_rect(canvas, x + k * 10, y, 8, 4, color);
    }
}

// 色の凡例。左から、1回、2回、3回、4回以上
// Color legend, from left: one, two, three, and four or more calls.
void draw_legend(Canvas& canvas, int x, int y, Color background) {
    for (int k = 0; k < 4; k++) {
        fill_rect(canvas, x + k * 10, y, 8, 6, count_color(k + 1, background));
    }
}

// 1フレームの仕事の量の棒。上の棒が色を計算した回数、下の細い棒が、Zプリパスで深度だけを書いたピクセルの数
// どちらも 1ピクセルが 500 回ぶん。単位が違う（色の計算は重い）ので、2本の長さを足し算して比べてはいけない
// Bars showing work per frame. The upper bar is shade calls; the thin lower bar is pixels that only wrote depth in the Z-prepass. / Each pixel represents 500 calls in either bar. Their units differ because shading is expensive, so do not add their lengths to compare total cost.
void draw_gauge(Canvas& canvas, const Frame& frame, int x, int y) {
    const int shade_length = frame.shade_total / 500;
    const int depth_length = frame.depth_only_total / 500;
    fill_rect(canvas, x, y, shade_length, 3, from_hex(0xF0F0F0));
    fill_rect(canvas, x, y + 4, depth_length, 2, from_hex(0x7080B0));
}

// 表示の種類
// View type.
enum class View {
    picture,  // ふつうの絵 / Normal image.
    counts,  // 色を計算した回数 / Shade call count.
    side_by_side,  // 左にふつうの絵、右に回数 / Normal image on the left, count view on the right.
};

// 描き終わった絵（canvas.pixels）を、view の見せ方に直して、印をつける
// Convert the finished image (canvas.pixels) to the selected view and draw markers.
void compose_view(Canvas& canvas, const Frame& frame, View view, int mode_number, Color background) {
    if (view == View::picture) {
        draw_gauge(canvas, frame, 2, 2);
        draw_mode_indicator(canvas, 2, canvas.height - 6, mode_number);
    } else if (view == View::counts) {
        canvas.pixels = make_count_image(canvas, frame, background);
        draw_gauge(canvas, frame, 2, 2);
        draw_mode_indicator(canvas, 2, canvas.height - 6, mode_number);
        draw_legend(canvas, canvas.width - 42, canvas.height - 8, background);
    } else {
        // 画面を左右に分け、縦横を半分に縮めて、真ん中の高さに並べる。同じフレームの絵と回数なので、見比べられる
        // Split the screen in half, shrink both images to half size, and center them vertically. They show the same frame for comparison.
        const std::vector<Color> picture = canvas.pixels;
        const std::vector<Color> counts = make_count_image(canvas, frame, background);
        const int panel_w = canvas.width / 2;
        const int panel_h = canvas.height / 2;
        const int panel_y = canvas.height / 4;

        std::fill(canvas.pixels.begin(), canvas.pixels.end(), background);
        paste_half(canvas, picture, 0, panel_y);
        paste_half(canvas, counts, panel_w, panel_y);
        draw_frame(canvas, 0, panel_y, panel_w, panel_h, from_hex(0x505070));
        draw_frame(canvas, panel_w, panel_y, panel_w, panel_h, from_hex(0x505070));
        draw_gauge(canvas, frame, 2, 2);
        draw_mode_indicator(canvas, 2, panel_y + panel_h - 7, mode_number);
        draw_legend(canvas, canvas.width - 42, panel_y + panel_h - 9, background);
    }
}

// モードを切り替えたときに、名前と、ピクセルごとの仕事の順番を、コンソールに出す
// discard の扱いは GPU によって違う。ここで言えるのは「この実験では、こうしている」だけ
// When changing mode, print its name and per-pixel work order to the console. / GPU discard behavior varies; this describes only this experiment.
void print_mode(int mode_number, const Mode& mode) {
    std::printf("mode %d: %s\n", mode_number, mode.name);
    switch (mode.pipeline) {
        case Pipeline::early_z:
            std::printf("  per pixel: depth test -> shade -> write\n");
            break;
        case Pipeline::late_z:
            if (mode.shader == Shader::depth_offset) {
                std::printf("  per pixel: shade -> depth test -> write (the shader decides the depth, so the test has to wait)\n");
            } else if (mode.shader == Shader::discard) {
                std::printf("  per pixel: shade -> depth test -> write (in this experiment, Early-Z is turned off as the strictest case)\n");
                std::printf("  what a real GPU does with discard depends on the GPU\n");
            } else {
                std::printf("  per pixel: shade -> depth test -> write (for comparison: the same picture as mode 2)\n");
            }
            break;
        case Pipeline::early_test_late_write:
            std::printf("  per pixel: depth test (read only) -> shade -> write depth and color unless discarded\n");
            std::printf("  a milder case than mode 4. what a real GPU does with discard depends on the GPU\n");
            break;
        case Pipeline::equal_depth:
            std::printf("  pass 1: write only the depth of all cubes. pass 2: shade only the pixels whose depth is exactly the same as the buffer\n");
            break;
        case Pipeline::depth_only:
            break;
    }
}

// 1フレームの数字をコンソールに出す。draw_ms はこのフレームの描く時間、average_ms は今のモードに変えてからの平均
// Print frame numbers to the console. draw_ms is this frame's draw time; average_ms is the mean since switching to this mode.
void print_stats(const Frame& frame, float draw_ms, float average_ms, int average_frames) {
    std::printf("  shade calls: %d   pixels rasterized: %d (depth-only pass: %d)   shade weight: %d lights\n",
                frame.shade_total, frame.fragment_total, frame.depth_only_total, frame.light_count);
    std::printf("  draw time: %.2f ms (average of %d frames in this mode: %.2f ms)\n",
                static_cast<double>(draw_ms), average_frames, static_cast<double>(average_ms));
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

    const Color background = from_hex(0x101030);

    // 透視投影の行列。縦の視野角は 10 度（望遠）。ニア 0.1、ファー 100 は #08 と同じ
    // Perspective projection matrix. Vertical field of view is 10 degrees (telephoto); near 0.1 and far 100, same as #08.
    const float aspect = static_cast<float>(canvas.width) / static_cast<float>(canvas.height);
    const Mat4 projection = perspective(to_radians(fov_y_degrees), aspect, 0.1f, 100.0f);

    const size_t pixel_count = canvas.pixels.size();
    int weight_index = weight_count - 1;  // 最初は一番重い / Heaviest mode at startup.
    Frame frame = {std::vector<float>(pixel_count, 1.0f), std::vector<int>(pixel_count, 0), 0, 0, 0, light_counts[weight_index], {}};

    int mode_number = 1;
    bool reversed = false;  // true なら、モードの描く順番を逆にする / If true, reverse the drawing order of modes.
    View view = View::picture;
    bool paused = false;
    // 止められるように、canvas.time とは別に数える
    // Count separately from canvas.time so the scene can be paused.
    float scene_time = 0.0f;  
    bool was_down[256] = {};

    // 次のフレームの数字を、コンソールに出すか
    // Whether to print the next frame's numbers to the console.
    bool report = true;
    // 今のモードに変えてからの、描く時間の合計とフレーム数
    // Total draw time and frame count since switching to the current mode.
    float draw_ms_sum = 0.0f;  
    int draw_frames = 0;

    std::printf("1-7: mode  O: reverse the drawing order  V: view  L: shade weight  P: print numbers  Space: pause  R: restart  Esc: quit\n");
    std::printf("shade weight: %s (%d lights)\n", weight_names[weight_index], frame.light_count);
    print_mode(mode_number, modes[mode_number - 1]);

    while (canvas.update()) {
        if (canvas.is_key_down(key_escape)) {
            break;
        }

        // モードの切り替え。同じキーをもう一度押すと、描く順番を元に戻して、数字を出し直す
        // Switch modes. Press the same key again to restore draw order and print numbers again.
        for (int k = 0; k < mode_count; k++) {
            if (key_pressed(canvas, '1' + k, was_down)) {
                mode_number = k + 1;
                reversed = false;
                report = true;
                draw_ms_sum = 0.0f;
                draw_frames = 0;
                print_mode(mode_number, modes[mode_number - 1]);
            }
        }

        if (key_pressed(canvas, 'O', was_down)) {
            reversed = !reversed;
            report = true;
            draw_ms_sum = 0.0f;
            draw_frames = 0;
            std::printf("drawing order: %s\n", (modes[mode_number - 1].front_to_back != reversed) ? "near to far" : "far to near");
        }
        if (key_pressed(canvas, 'V', was_down)) {
            if (view == View::picture) {
                view = View::counts;
                std::printf("view: shade calls per pixel (blue 1, green 2, yellow 3, red 4 or more)\n");
            } else if (view == View::counts) {
                view = View::side_by_side;
                std::printf("view: side by side (left: picture, right: shade calls per pixel)\n");
            } else {
                view = View::picture;
                std::printf("view: picture\n");
            }
        }
        if (key_pressed(canvas, 'L', was_down)) {
            // 光の数が変わると、描く時間も変わる。平均を取り直す
            // Changing the number of lights changes draw time; recalculate the average.
            weight_index = (weight_index + 1) % weight_count;
            frame.light_count = light_counts[weight_index];
            report = true;
            draw_ms_sum = 0.0f;
            draw_frames = 0;
            std::printf("shade weight: %s (%d lights)\n", weight_names[weight_index], frame.light_count);
        }
        if (key_pressed(canvas, 'P', was_down)) {
            report = true;
        }
        if (key_pressed(canvas, key_space, was_down)) {
            paused = !paused;
            std::printf("paused: %s\n", paused ? "yes" : "no");
        }
        if (key_pressed(canvas, 'R', was_down)) {
            scene_time = 0.0f;
        }
        if (!paused) {
            scene_time += canvas.delta_time;
        }

        Mode mode = modes[mode_number - 1];
        if (reversed) {
            mode.front_to_back = !mode.front_to_back;
        }

        // 描く時間を測る。色を計算した回数の絵を作る時間や、画面に映す時間は入れない
        // Measure draw time. Excludes creating the shade-call image and displaying it.
        const auto start = std::chrono::steady_clock::now();
        draw_scene(canvas, frame, projection, mode, background, scene_time);
        const float draw_ms = std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - start).count();
        draw_ms_sum += draw_ms;
        draw_frames += 1;

        if (report) {
            print_stats(frame, draw_ms, draw_ms_sum / static_cast<float>(draw_frames), draw_frames);
            report = false;
        }

        compose_view(canvas, frame, view, mode_number, background);
        canvas.present();
    }
}
