#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <numbers>
#include <sstream>
#include <string>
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

// 内積。長さ1の向きどうしなら、向きのそろい具合（同じ向きで 1、直角で 0、反対向きで -1）になる
// Dot product. For unit directions, it measures how well they align: 1 for the same direction, 0 for perpendicular, and -1 for opposite directions.
float dot(Vec3 a, Vec3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

// 外積。a にも b にも垂直な向きを返す。例：右 (1, 0, 0) と上 (0, 1, 0) の外積は、奥 (0, 0, 1)
// a と b の順番を入れ替えると、向きが逆になる。長さは、a と b が作る平行四辺形の面積と同じ
// Cross product. Return a direction perpendicular to both a and b. For example, right (1, 0, 0) crossed with up (0, 1, 0) points away (0, 0, 1).
// Swapping a and b reverses the direction. The length equals the area of the parallelogram formed by a and b.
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

// (x0, y0) から (x1, y1) まで、1ピクセルずつ進みながら線を引く
// Draw a line from (x0, y0) to (x1, y1), moving one pixel at a time.
void draw_line(Canvas& canvas, int x0, int y0, int x1, int y1, Color color) {
    const int dx = x1 - x0;
    const int dy = y1 - y0;

    // x と y のうち長いほうの軸で数える。短いほうは1歩で1マス以下しか動かないので、間が空かない
    // Count along the longer of the x and y axes. The shorter axis moves by at most one cell per step, so there are no gaps.
    const int steps = std::max(std::abs(dx), std::abs(dy));

    // 始点と終点が同じ場所だと steps が 0 になり、下の割り算ができない。点を1つ打って終わる
    // If the start and end are the same, steps is 0 and the division below is not possible. Draw one point and return.
    if (steps == 0) {
        set_pixel(canvas, x0, y0, color);
        return;
    }

    for (int i = 0; i <= steps; i++) {
        // t は 0（始点）から 1（終点）まで進む割合
        // t is the fraction along the line, from 0 (start) to 1 (end).
        const float t = static_cast<float>(i) / static_cast<float>(steps);

        // 切り捨て（static_cast<int> だけ）だと、いつも 0 の向きに削れて線が片側にずれる。最も近いピクセルに丸める
        // Truncating with static_cast<int> always rounds toward 0 and shifts the line to one side. Round to the nearest pixel.
        const int x = x0 + static_cast<int>(std::round(static_cast<float>(dx) * t));
        const int y = y0 + static_cast<int>(std::round(static_cast<float>(dy) * t));
        set_pixel(canvas, x, y, color);
    }
}

// 点が入っているピクセルを調べてから、線を引く。位置は小数で受け取る
// Check which pixels contain the endpoints before drawing the line. Receive positions as floating-point values.
void draw_line(Canvas& canvas, Vec2 a, Vec2 b, Color color) {
    // 画面から遠く離れた点を含む線は、引かずに捨てる
    // z がほぼ 0 だと、割り算の答えがとても大きくなる。そのまま引くと、何億歩も進んで固まる。int に入りきらない大きさだと、壊れる
    // カメラの近くを正しく扱う方法は、#12 で作る
    // NaN は、どんな数と比べても false になる。だから「範囲の中」を調べて ! を付ける形にすると、NaN もここで捨てられる
    // Skip lines that contain points far outside the screen.
    // When z is almost 0, dividing by it produces a very large number. Drawing the line as is can take hundreds of millions of steps and freeze the program. If the value is too large for int, it can break.
    // We will handle points near the camera correctly in #12.
    // NaN compares false with every number. So checking whether a point is in range and negating the result also skips NaN here.
    const float limit = 10000.0f;
    if (!(std::abs(a.x) < limit && std::abs(a.y) < limit && std::abs(b.x) < limit && std::abs(b.y) < limit)) {
        return;
    }

    // ピクセル (x, y) は、x 〜 x+1、y 〜 y+1 の範囲を受け持ち、真ん中が +0.5 の位置にある
    // だから、小数の位置が入っているピクセルの番号は、切り捨て（floor）で決まる。四捨五入だと半ピクセルずれる
    // Pixel (x, y) covers the range from x to x+1 and y to y+1, with its center at +0.5.
    // So find the pixel containing a fractional position by truncating (floor). Rounding would shift it by half a pixel.
    const int x0 = static_cast<int>(std::floor(a.x));
    const int y0 = static_cast<int>(std::floor(a.y));
    const int x1 = static_cast<int>(std::floor(b.x));
    const int y1 = static_cast<int>(std::floor(b.y));
    draw_line(canvas, x0, y0, x1, y1, color);
}

// a から b へ向かう線から見て、p が右にあればプラス、左にあればマイナス、線の上なら 0 を返す
// 右と左は、画面に映った向きのまま。画面の y は下向きなので、数学の教科書の図とは逆に見える
// 値の大きさは、a, b, p を頂点とする三角形の面積の2倍になっている
// Return a positive value if p is to the right of the directed line from a to b, a negative value if it is to the left, and 0 if it is on the line.
// Right and left are based on the screen as shown. Since screen y points down, they look reversed from diagrams in math books.
// The absolute value is twice the area of the triangle with vertices a, b, and p.
float edge_function(Vec2 a, Vec2 b, Vec2 p) {
    return (b.x - a.x) * (p.y - a.y) - (b.y - a.y) * (p.x - a.x);
}

// 三角形の辺 a → b が、上の辺か左の辺かを返す
// 頂点が画面の上で時計回りなら、三角形の中は、進む向きから見て右側にある
// 右へ進む水平な辺は、中が下にあるので上の辺。上へ進む辺は、中が右にあるので左の辺
// Return whether triangle edge a -> b is a top edge or a left edge.
// If the vertices are clockwise on screen, the inside of the triangle is on the right as we move along an edge.
// For a horizontal edge going right, the inside is below it, so it is a top edge. For an edge going up, the inside is to the right, so it is a left edge.
bool is_top_left(Vec2 a, Vec2 b) {
    const bool is_top = (a.y == b.y) && (b.x > a.x);
    const bool is_left = b.y < a.y;
    return is_top || is_left;
}

// 辺の値 e が、三角形の内側かを返す
// 0 より大きければ中。ちょうど 0（線の上）は、上の辺と左の辺の上だけ自分のものにする
// 隣の三角形と共有する辺は、片方では左（か上）、もう片方では右（か下）になるので、ちょうど1回だけ塗られる
// Return whether edge value e is inside the triangle.
// A value greater than 0 is inside. For exactly 0 (on the edge), include only top and left edges.
// A shared edge is left (or top) for one triangle and right (or bottom) for the other, so it is drawn exactly once.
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
// 画面の上の位置は x, y で決まる。z は深度なので、辺の判定には使わない
// Take only x and y from Vec3 to make a Vec2.
// The screen position depends on x and y. z is depth, so it is not used to test the edges.
Vec2 to_vec2(Vec3 v) {
    return Vec2{v.x, v.y};
}

// ここに、この回で書くものを足していく
//   Texture            … 貼る画像（幅・高さ・テクセルの並び）を持つ構造体
//   read_int16, read_int32 … BMP ファイルのバイト列から、2バイト・4バイトの整数を読む関数
//   load_bmp           … BMP ファイル（24 ビット）を読んで、Texture に入れる関数。色は青・緑・赤の順、行の終わりの詰め物、下の行から並んでいる、を読み込みの中で片付ける
//   make_solid_texture … 1色だけの 1×1 の画像を作る関数。UV を持たないティーポットに貼って、床や板と同じ描き方で描くため
//   draw_texture       … 読み込んだ画像を、画面の左上にそのまま並べる関数。画像が正しく読めたかを、目で確かめる
//   sample_nearest     … 画像から、UV の位置の色を1つ取る関数（最近傍、繰り返し）
//   uv_to_color        … UV を、色として見られる 0〜255 に直す関数（u が赤、v が緑）
//   ScreenVertex       … w で割ったあとの頂点。画面の位置と深度、1 / w、UV を持つ
// Add what we write in this episode here.
// Texture ... A structure that stores an image to apply (width, height, and texels).
// read_int16, read_int32 ... Functions that read 2-byte and 4-byte integers from a BMP byte array.
// load_bmp ... A function that reads a 24-bit BMP into Texture. It handles blue-green-red color order, row padding, and rows stored from bottom to top.
// make_solid_texture ... A function that makes a 1x1 image with one color. Apply it to the teapot without UVs so it can be drawn like the floor and board.
// draw_texture ... A function that copies the loaded image to the top left of the screen so we can check it by eye.
// sample_nearest ... A function that samples a color at a UV position (nearest-neighbor filtering, with wrapping).
// uv_to_color ... A function that converts UV to a color from 0 to 255 (u is red, v is green).
// ScreenVertex ... A vertex after dividing by w. It stores screen position, depth, 1 / w, and UV.

// この回で、fill_triangle を書き換える
// 頂点は、Vec3 の代わりに ScreenVertex にする。color の代わりに、画像（texture）と、面の明るさ（light）、UV を色で見る切り替え（show_uv）を受け取る
// 三角形の中で、UV を重心座標で混ぜて、画像から色を取る。ここで、重心座標の w0, w1, w2 は、これから出てくる w（奥行き）と紛らわしいので、b0, b1, b2 に呼び名を変える
// a, b, c を頂点とする三角形の中を、color で塗る
// 頂点の x, y は画面のピクセルの位置で、z は w で割ったあとの深度（0 が手前、1 が奥）
// 頂点は、画面の上で時計回りに並べる。反時計回りだと面積がマイナスになり、何も塗られない
// depth_buffer は、ピクセルごとに、今までに塗ったものの中で一番手前の深度を覚えておく表。canvas.pixels と同じ並びで、(x, y) は depth_buffer[y * canvas.width + x]
// Rewrite fill_triangle in this episode.
// Use ScreenVertex instead of Vec3 for vertices. Pass the image (texture), face brightness (light), and a toggle to show UV as color (show_uv) instead of color.
// Interpolate UVs inside the triangle with barycentric coordinates and sample the image. Here, call the barycentric weights b0, b1, and b2 so they are not confused with w (depth), which appears next.
// Fill the triangle with vertices a, b, and c in color color.
// The vertex x and y values are screen pixel positions, and z is depth after dividing by w (0 is near, 1 is far).
// Order vertices clockwise on screen. A counterclockwise order gives a negative area, so nothing is filled.
// depth_buffer stores the nearest depth drawn so far for each pixel. It uses the same order as canvas.pixels, where (x, y) is depth_buffer[y * canvas.width + x].
void fill_triangle(Canvas& canvas, std::vector<float>& depth_buffer, Vec3 a, Vec3 b, Vec3 c, Color color) {
    // 辺の判定は、画面の上の位置（x, y）だけで行う
    // Test edges using only the screen position (x, y).
    const Vec2 a_xy = to_vec2(a);
    const Vec2 b_xy = to_vec2(b);
    const Vec2 c_xy = to_vec2(c);

    // 三角形全体の面積の2倍。各辺の値をこれで割ると、頂点ごとの割合になる
    // 0 のときは割れないので、塗らずに終わる
    // Twice the triangle's area. Divide each edge value by this to get the weight for each vertex.
    // If it is 0, division is not possible, so do not fill the triangle.
    const float area = edge_function(a_xy, b_xy, c_xy);
    if (area <= 0.0f) {
        return;
    }

    // 三角形をぎりぎり囲む四角形を求める。この四角形の中のピクセルだけ調べれば足りる
    // 画面の外は塗れない（set_pixel が捨てる）。深度バッファにも、画面の外の場所はないので、はみ出して読み書きすると壊れる
    // だから、範囲を画面の中に切り詰める。大きく外へはみ出した三角形で、無駄な繰り返しをしないためでもある
    // 小数のまま切り詰めてから整数にするのは、とても大きな値を int にすると壊れるため
    // Find the tight bounding rectangle around the triangle. We only need to check the pixels inside it.
    // We cannot draw outside the screen (set_pixel skips those pixels). The depth buffer has no entries outside the screen either, so reading or writing past it would break the program.
    // Clamp the range to the screen. This also avoids wasted loops for triangles that extend far outside it.
    // Clamp while the values are still floats, before converting to int, because converting a very large value to int would break the program.
    const float last_x = static_cast<float>(canvas.width - 1);
    const float last_y = static_cast<float>(canvas.height - 1);
    const float box_min_x = std::clamp(std::min(a.x, std::min(b.x, c.x)), 0.0f, last_x);
    const float box_max_x = std::clamp(std::max(a.x, std::max(b.x, c.x)), 0.0f, last_x);
    const float box_min_y = std::clamp(std::min(a.y, std::min(b.y, c.y)), 0.0f, last_y);
    const float box_max_y = std::clamp(std::max(a.y, std::max(b.y, c.y)), 0.0f, last_y);

    // 小数の範囲を、外へ広げて整数にする。ぎりぎり内側のピクセルを取りこぼさないため
    // Round the fractional range outward to integers so we do not miss pixels at the edge.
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
            // ピクセルは点ではなく小さなマス。マスを代表する点は、真ん中（+0.5）にする
            // 整数の位置のままだと、整数の位置に置いた辺の上に、判定の点がいつも乗ってしまう
            // A pixel is a small square, not a point. Use its center (+0.5) as the representative point.
            // If we use integer positions, the test point always lies on edges placed at integer positions.
            const Vec2 p = {static_cast<float>(x) + 0.5f, static_cast<float>(y) + 0.5f};

            // 3本の辺それぞれについて、p が右側にいるか調べる
            // For each of the three edges, check whether p is on the right side.
            const float e0 = edge_function(b_xy, c_xy, p);
            const float e1 = edge_function(c_xy, a_xy, p);
            const float e2 = edge_function(a_xy, b_xy, p);

            if (covers(e0, top_left0) && covers(e1, top_left1) && covers(e2, top_left2)) {
                // 重心座標。辺の値を面積で割ると、合計がちょうど 1 になる3つの数になる
                // w0 は a の割合。a に近いほど、a の向かい側の辺 b → c が作る三角形が大きくなるため
                // Barycentric coordinates. Dividing each edge value by the area gives three weights that add up to 1.
                // w0 is the weight for a. The closer a point is to a, the larger the triangle formed by the point and the opposite edge b -> c.
                const float w0 = e0 / area;
                const float w1 = e1 / area;
                const float w2 = e2 / area;

                // 深度も、同じ割合で混ぜる。w で割ったあとの深度は、画面の上でまっすぐ（一次式で）変わるので、そのまま混ぜてよい
                // Blend depth with the same weights. Depth after dividing by w changes linearly on screen, so it can be blended directly.
                const float depth = w0 * a.z + w1 * b.z + w2 * c.z;

                // 今までに塗ったものより手前のときだけ、色を塗って、記録も書き換える（深度テスト）
                // Only draw the color and update the depth record if this pixel is closer than what has been drawn so far (depth test).
                const int index = y * canvas.width + x;
                if (depth < depth_buffer[index]) {
                    depth_buffer[index] = depth;
                    set_pixel(canvas, x, y, color);
                }
            }
        }
    }
}

// 度をラジアンに直す。sin と cos はラジアンで受け取るため
// 半周が 180 度で、π ラジアン。だから 180 で割って π を掛ける
// Convert degrees to radians because sin and cos use radians.
// A half turn is 180 degrees, or pi radians, so divide by 180 and multiply by pi.
float to_radians(float degrees) {
    return degrees * std::numbers::pi_v<float> / 180.0f;
}

// 4つの数の組。3D の点（x, y, z）に、4つ目の数 w を足したもの
// 点を表すときは、w を 1 にしておく。そうすると、行列で「移動」も掛け算で書ける
// A group of four numbers. Add a fourth value w to a 3D point (x, y, z).
// Set w to 1 for a point. This lets us write translation as matrix multiplication.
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

// 行列 × 点。点を、行列が表す動きで動かす。行列は左に書く（M * v）
// 結果の上から i 番目の数は、行列の i 行目と、点の4つの数を、掛けて足したもの
// Matrix times point. Apply the motion represented by the matrix to the point. Write the matrix on the left (M * v).
// The i-th result is the sum of each value in row i multiplied by the corresponding one of the point's four values.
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

// 行列 × 行列。2つの動きを、1つの行列にまとめる
// (a * b) * v は、a * (b * v) と同じ。つまり、先に b の動きをして、次に a の動きをする
// 右側の行列から順に効くので、書いた順番と、動く順番は逆になる
// Matrix times matrix. Combine two transformations into one matrix.
// (a * b) * v is the same as a * (b * v). In other words, apply b first, then a.
// Matrices take effect from the right, so the order of written matrices is the reverse of the order of motion.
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

// 何も動かさない行列。掛けても相手が変わらない（数の 1 のようなもの）
// The identity matrix. Multiplying by it leaves the other value unchanged, like multiplying a number by 1.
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
    Mat4 r = identity();  // 何もしない行列から始める / Start with the identity matrix.
    // 一番右の列に、動かす量を入れる。点の w（= 1）に掛かって、足し算になる
    // Put the translation in the rightmost column. Multiplying the point's w (= 1) adds it to the position.
    r.m[0][3] = x;  
    r.m[1][3] = y;
    r.m[2][3] = z;
    return r;
}

// 大きさを s 倍にする行列。原点からの距離が s 倍になる
// A matrix that scales by s. The distance from the origin becomes s times larger.
Mat4 scale(float s) {
    Mat4 r = identity();
    r.m[0][0] = s;
    r.m[1][1] = s;
    r.m[2][2] = s;
    return r;
}

// y 軸のまわりに angle だけ回す行列。angle はラジアン
// 中身は #06 の rotate_y の式を、4×4 の表に並べ直しただけ。回る向きも同じ
// A matrix that rotates by angle around the y axis. angle is in radians.
// It is the #06 rotate_y formula rearranged into a 4x4 matrix. It turns the same way.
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
// こちらも #06 の rotate_x と同じ向き。プラスの角度だと、手前が上がって、奥が下がる
// A matrix that rotates by angle around the x axis. angle is in radians.
// It turns the same way as rotate_x in #06. A positive angle raises the front and lowers the back.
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

// 透視投影の行列。カメラは原点にいて、+Z（奥）を向いている
// fov_y は縦の視野角（ラジアン）、aspect は画面の横 ÷ 縦
// near_z より近いものと、far_z より遠いものは映さない。この行列を掛けて w で割ると、z が near_z で 0、far_z で 1 になる
// （near と far は Windows のヘッダーで別の意味に使われている名前なので、避けている）
// Perspective projection matrix. The camera is at the origin and faces +Z (away).
// fov_y is the vertical field of view (in radians), and aspect is screen width / height.
// Objects closer than near_z or farther than far_z are not shown. After multiplying by this matrix and dividing by w, z is 0 at near_z and 1 at far_z.
// (We avoid the names near and far because Windows headers use them for other things.)
Mat4 perspective(float fov_y, float aspect, float near_z, float far_z) {
    // 視野角が狭いほど、f は大きくなって、絵が拡大される。縦 90 度なら f は 1
    // The narrower the field of view, the larger f becomes and the more the image is magnified. At a 90-degree vertical field of view, f is 1.
    const float f = 1.0f / std::tan(fov_y * 0.5f);

    Mat4 r = {};
    // 画面は横長なので、x は縦横比で割って、縦と同じ縮尺にそろえる
    // The image is wide, so divide x by the aspect ratio to use the same scale as the vertical axis.
    r.m[0][0] = f / aspect;  
    r.m[1][1] = f;
    r.m[2][2] = far_z / (far_z - near_z);
    r.m[2][3] = -near_z * far_z / (far_z - near_z);
    // 一番下の行で、z の値を w にコピーする。あとで w で割ると、z で割ったことになる
    // Copy the z value to w in the bottom row. Dividing by w later is then equivalent to dividing by z.
    r.m[3][2] = 1.0f;  
    return r;
}

// この回で、ここに、Vertex（透視投影まで掛け終わった位置と、UV。w で割る前）を足す
// to_screen は、Vec4 の代わりに Vertex を受け取って、Vec3 の代わりに ScreenVertex を返す形に書き換える。1 / w も、頂点に持たせる
// w で割ってから、画面のピクセルの位置と深度にする。clip は、透視投影まで掛け終わった点
// 返す Vec3 の x, y は画面のピクセルの位置で、z は w で割ったあとの深度（ニアで 0、ファーで 1）
// カメラの後ろ（w が 0 以下）の点は、ここでは正しく扱えない。#12 で片付ける
// Add Vertex here in this episode. It stores position after perspective projection and UV, before dividing by w.
// Rewrite to_screen to take Vertex instead of Vec4 and return ScreenVertex instead of Vec3. Store 1 / w in the vertex too.
// Divide by w to get screen pixel positions and depth. clip is the point after perspective projection.
// In the returned Vec3, x and y are screen pixel positions, and z is depth after dividing by w (0 at the near plane, 1 at the far plane).
// Points behind the camera (w <= 0) are not handled correctly here. We will fix this in #12.
Vec3 to_screen(const Canvas& canvas, Vec4 clip) {
    // w で割ると、画面に映る範囲が、x も y も -1〜1 になる。#06 の「z で割る」にあたる
    // Dividing by w maps the visible range to -1 to 1 on both x and y. This is the matrix version of dividing by z in #06.
    const float nx = clip.x / clip.w;
    const float ny = clip.y / clip.w;

    // z も w で割る。perspective の行列が、割ったあとに、ニアで 0、ファーで 1 になるように作ってある
    // Divide z by w too. The perspective matrix is built so the result is 0 at the near plane and 1 at the far plane.
    const float depth = clip.z / clip.w;

    // -1〜1 に 1 を足して半分にすると 0〜1。そこに画面の幅と高さを掛けると、ピクセルの位置になる
    // 画面の y は下向きなので、y は 1 から引いて上下をひっくり返す
    // Add 1 to the range -1 to 1 and divide by 2 to get 0 to 1. Multiply by the screen width and height to get pixel coordinates.
    // Screen y points down, so subtract y from 1 to flip it vertically.
    const float sx = (nx + 1.0f) * 0.5f * static_cast<float>(canvas.width);
    const float sy = (1.0f - ny) * 0.5f * static_cast<float>(canvas.height);
    return Vec3{sx, sy, depth};
}

// この回で、Mesh に uvs（頂点ごとの UV 座標）を足す。positions と同じ数。OBJ から読んだモデルは UV を持たないので、空のまま
// 三角形の集まり。頂点の位置の並びと、三角形の番号の並びを、別々に持つ
// 1つの頂点を、いくつもの三角形が使い回すため。同じ頂点の位置を、何度も書かずに済む
// Add uvs to Mesh for the UV coordinates of each vertex. There are as many as positions. Models loaded from OBJ have no UVs, so this is empty.
// A mesh is a collection of vertices and triangles. Store the vertex positions and triangle indices separately.
// Many triangles reuse the same vertex, so we do not have to write the same position again and again.
struct Mesh {
    std::vector<Vec3> positions;  // 頂点の位置 / Vertex position.
    // 3つで1つの三角形。positions の何番目の頂点を使うかの番号（0 から数える）
    // One triangle made from three vertex indices into positions (counting from 0).
    std::vector<int> indices;  
};

// OBJ ファイルを読んで、mesh に入れる。読めたら true
// OBJ は文字で書かれたファイル。ここで使うのは、頂点の行 "v x y z" と、三角形の行 "f a b c" だけ
// ほかの行（# で始まるコメントや、vn、vt など）は読み飛ばす
// Read an OBJ file into mesh. Return true if it was read successfully.
// OBJ is a text file. We only use vertex lines ("v x y z") and triangle lines ("f a b c") here.
// Skip other lines, such as comments that start with #, vn, and vt.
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
        // 1行を、空白で区切って読めるようにする。最初の言葉で、何の行かが決まる
        // Read one space-separated line. The first word tells what kind of line it is.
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
            // 壊れた三角形を作らないように、数だけ数えて飛ばす
            // This parser cannot handle lines with fewer than three readable indices or more than three (such as a quad). Count and skip them so they do not create broken triangles.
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

    // 大きさと位置を合わせる手がかりとして、x, y, z の最小と最大を出す。モデルによって、大きさも位置もばらばらなため
    // Print the minimum and maximum x, y, and z values as a guide for matching model size and position. Models can vary in both.
    Vec3 min_p = mesh.positions[0];
    Vec3 max_p = mesh.positions[0];
    for (const Vec3& p : mesh.positions) {
        min_p = Vec3{std::min(min_p.x, p.x), std::min(min_p.y, p.y), std::min(min_p.z, p.z)};
        max_p = Vec3{std::max(max_p.x, p.x), std::max(max_p.y, p.y), std::max(max_p.z, p.z)};
    }
    std::printf("loaded: %s\n", path);
    std::printf("vertices: %d\n", static_cast<int>(mesh.positions.size()));
    std::printf("triangles: %d\n", static_cast<int>(mesh.indices.size() / 3));
    std::printf("x: %.4f to %.4f\n", min_p.x, max_p.x);
    std::printf("y: %.4f to %.4f\n", min_p.y, max_p.y);
    std::printf("z: %.4f to %.4f\n", min_p.z, max_p.z);
    return true;
}

// ここに、床と板を作る関数を足す
//   make_floor … 寝かせた床の四角形（三角形2つ）を作る関数。UV は、奥へ 0〜8、右へ 0〜3 と変わって、画像が繰り返される
//   make_board … 立てた板の四角形（三角形2つ）を作る関数。UV は、画像の左上が (0, 0)、右下が (1, 1)
// Add functions to create a floor and a board here.
// make_floor ... A function that creates a flat floor quad (two triangles). UV ranges from 0 to 8 into the distance and 0 to 3 to the right, repeating the image.
// make_board ... A function that creates a standing board quad (two triangles). UV runs from (0, 0) at the image's top left to (1, 1) at its bottom right.

// 三角形 a, b, c の法線。面に垂直で、長さが1の向き
// 三角形の2本の辺（a から b と、a から c）の外積を取る。画面の上で時計回りに並んだ三角形（表）では、この順番で取ると、外へ向く
// 長さを1にしておくのは、あとの内積を「向きのそろい具合」にするため
// Normal for triangle a, b, c. It is a unit direction perpendicular to the surface.
// Take the cross product of its two edges (from a to b and from a to c). For a clockwise triangle on screen (front-facing), this order points outward.
// Make its length 1 so later dot products show how closely directions align.
Vec3 face_normal(Vec3 a, Vec3 b, Vec3 c) {
    return normalize(cross(b - a, c - a));
}

// 法線（長さ1、各成分は -1〜1）を、色として見られる 0〜255 に直す
// 右を向くほど赤く、上を向くほど緑に、奥を向くほど青くなる。目に見えない向きを、目に見える色にして確かめるための表示
// Convert a normal (length 1, each component from -1 to 1) to a color from 0 to 255.
// It becomes redder when it points right, greener when it points up, and bluer when it points away. This debug view turns an invisible direction into a visible color.
Color normal_to_color(Vec3 n) {
    // -1〜1 に 1 を足して半分にすると 0〜1。それを 255 倍する
    // Add 1 to the range -1 to 1 and divide by 2 to get 0 to 1. Then multiply by 255.
    const float r = (n.x + 1.0f) * 0.5f * 255.0f;
    const float g = (n.y + 1.0f) * 0.5f * 255.0f;
    const float b = (n.z + 1.0f) * 0.5f * 255.0f;
    return Color{
        static_cast<uint8_t>(r + 0.5f),  // + 0.5 で四捨五入する / Add 0.5 to round to the nearest integer.
        static_cast<uint8_t>(g + 0.5f),
        static_cast<uint8_t>(b + 0.5f),
    };
}

// この回で、draw_mesh を書き換える
// base_color の代わりに、三角形に貼る画像（texture）を受け取る。show_normals は、この回では使わなくなるので、show_uv に差し替える（normal_to_color も使わない）
// 頂点ごとに、UV を持たせた Vertex を作って、to_screen に渡す。UV を持たないメッシュは、全部の頂点の UV を (0, 0) にする
// 光の当たり具合（light）は、これまでどおり三角形ごとに求めて、色にする代わりに fill_triangle へ渡す
// mesh の三角形を、1つずつ塗る。裏を向いた三角形は、塗らずに捨てる
// model は、メッシュを世界の中に置く行列（自分の動き）。view_projection は、世界を画面に映す行列（世界の傾きと押し出し、透視投影）
// base_color は、光が真正面から当たったときの色。to_light は、面から光へ向かう向き（長さ1）。show_normals が true なら、光の代わりに法線を色にして塗る
// Rewrite draw_mesh in this episode.
// Pass the image to apply to the triangles (texture) instead of base_color. Replace show_normals with show_uv, which is used in this episode instead (normal_to_color is no longer used).
// Create a Vertex for each vertex with its UV and pass it to to_screen. For a mesh without UVs, set every vertex UV to (0, 0).
// As before, calculate light for each triangle, but pass it to fill_triangle instead of using it to choose the color.
// Fill each triangle in mesh. Skip triangles facing backward.
// model is the matrix that places the mesh in the world (its own motion). view_projection maps the world to the screen (world rotation and translation, then perspective projection).
// base_color is the color when light hits the surface straight on. to_light is the unit direction from the surface to the light. When show_normals is true, show the normal as a color instead of using the light.
void draw_mesh(Canvas& canvas, std::vector<float>& depth_buffer, const Mesh& mesh, const Mat4& model, const Mat4& view_projection, Color base_color, Vec3 to_light, bool show_normals) {
    // 頂点を先に全部、世界の中の位置と、画面の位置・深度にする。1つの頂点は何枚もの三角形が使うので、1回ずつ計算すれば足りる
    // 法線を求めるときに、世界の中の位置も使うので、画面の位置と一緒に取っておく
    // Convert every vertex to its position in the world and its screen position and depth first. Since several triangles can use one vertex, calculate each vertex only once.
    // Keep its world position along with its screen position because we need the world position to find the normal.
    std::vector<Vec3> world;
    std::vector<Vec3> screen;
    world.reserve(mesh.positions.size());
    screen.reserve(mesh.positions.size());
    for (const Vec3& p : mesh.positions) {
        const Vec4 placed = model * Vec4{p.x, p.y, p.z, 1.0f};
        world.push_back(Vec3{placed.x, placed.y, placed.z});
        screen.push_back(to_screen(canvas, view_projection * placed));
    }

    const int vertex_count = static_cast<int>(mesh.positions.size());
    const int triangle_count = static_cast<int>(mesh.indices.size() / 3);
    for (int i = 0; i < triangle_count; i++) {
        const int ia = mesh.indices[i * 3];
        const int ib = mesh.indices[i * 3 + 1];
        const int ic = mesh.indices[i * 3 + 2];

        // ファイルは外から来るものなので、壊れているかもしれない。番号が頂点の外を指していたら、その三角形は飛ばす
        // 配列の外を読むと、プログラムが壊れるため（#01 の、画面の外を書かないための判定と同じ考え方）
        // Files come from outside the program and may be broken. If an index points past the end of the vertex list, skip that triangle.
        // Reading outside an array would break the program (same idea as the check in #01 that keeps us from writing outside the screen).
        if (ia < 0 || ia >= vertex_count || ib < 0 || ib >= vertex_count || ic < 0 || ic >= vertex_count) {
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

        // 法線は、世界の中の位置から求める。光の向きも世界の座標で決めているので、そろえるため
        // モデルの座標のまま求めると、モデルが回っても法線が回らない。そうすると、光がモデルと一緒に回って見える
        // Find the normal from positions in the world. The light direction is also in world space, so both use the same space.
        // If we find the normal in model space, it will not rotate with the model. Then the light will appear to turn with it.
        const Vec3 normal = face_normal(world[ia], world[ib], world[ic]);

        Color color = base_color;
        if (show_normals) {
            color = normal_to_color(normal);
        } else {
            // ランバートの式。明るさは、法線と光へ向かう向きの内積
            // 光と反対を向いた面は内積がマイナスになるが、光の量はマイナスにならないので 0 にする
            // Lambert's formula. Brightness is the dot product of the normal and the direction to the light. A surface facing away from the light has a negative dot product; clamp it to 0 because light cannot be negative.
            const float diffuse = std::max(0.0f, dot(normal, to_light));

            // 光が当たらない面も真っ黒にならないよう、全体に少しだけ明るさを足す（環境光）
            // 足した分を 1 から引いておくと、一番明るい面でも、明るさは 1 を超えない
            // Add a little light everywhere (ambient light) so surfaces away from the light are not completely black.
            // Subtract the added amount from 1 so even the brightest surface does not exceed brightness 1.
            const float ambient = 0.2f;
            const float light = ambient + (1.0f - ambient) * diffuse;
            color = scale_color(base_color, light);
        }

        fill_triangle(canvas, depth_buffer, a, b, c, color);
    }
}

// 深度バッファを、白黒の絵にして画面に出す。手前ほど黒、奥ほど白。何も塗られていないピクセル（1.0）は真っ白
// 色と違って、深度は目に見えない。絵にして初めて、バッファの中身が確かめられる
// Show the depth buffer on screen as a grayscale image. Near pixels are black and far pixels are white. Pixels with nothing drawn (1.0) are pure white.
// Unlike color, depth is not visible. Turning it into an image lets us inspect the buffer.
void draw_depth_buffer(Canvas& canvas, const std::vector<float>& depth_buffer) {
    // 何かが塗られたピクセルの、一番手前と一番奥の深度を探す
    // Find the nearest and farthest depth among pixels that have something drawn.
    float nearest = 1.0f;
    float farthest = 0.0f;
    for (int i = 0; i < canvas.width * canvas.height; i++) {
        if (depth_buffer[i] < 1.0f) {
            nearest = std::min(nearest, depth_buffer[i]);
            farthest = std::max(farthest, depth_buffer[i]);
        }
    }

    // 深度は 1 の近くに詰まる。ニア 0.1・ファー 100 だと、この場面のティーポットは、どこも 0.98〜0.99 ほどに収まる
    // そのまま 0〜255 の灰色にすると、ほぼ真っ白で見分けがつかない。見つけた範囲だけを、黒〜灰色に引き伸ばして見る
    // 深度がなぜ詰まるのかは、のちの番外編で（Zファイティングと深度の精度）
    // 一番奥の灰色は、背景の真っ白と見分けがつくように、255 ではなく 200 で止める
    // Depth values cluster near 1. With a near plane of 0.1 and a far plane of 100, every part of the teapot in this scene has a depth around 0.98 to 0.99.
    // Mapping this range directly to grayscale from 0 to 255 makes it almost all white and hard to read. Stretch the observed range from black to gray instead.
    // A later extra episode explains why depth values cluster (Z-Fighting and Depth Precision).
    // Stop the farthest gray at 200 instead of 255 so it is easy to tell from the pure white background.
    const float range = farthest - nearest;
    for (int y = 0; y < canvas.height; y++) {
        for (int x = 0; x < canvas.width; x++) {
            const float depth = depth_buffer[y * canvas.width + x];
            uint8_t gray = 255;
            if (depth < 1.0f) {
                const float t = (range > 0.0f) ? (depth - nearest) / range : 0.0f;
                gray = static_cast<uint8_t>(t * 200.0f);
            }
            set_pixel(canvas, x, y, Color{gray, gray, gray});
        }
    }
}

int main() {
    Canvas canvas(320, 180, 4);  // 320×180 の絵を、4倍に拡大して表示する / Display a 320x180 image enlarged 4 times.

    // この回で、ここに、画像の読み込み（brick.bmp と doodle.bmp）を足す。画像も、モデルと同じ作業フォルダから探す
    // mesh は teapot_mesh と呼び名を変える。読めたかどうかは、モデルと2枚の画像の3つとも調べる
    // モデルを読む。ファイルは、作業フォルダ（Visual Studio の F5 なら、プロジェクトのフォルダ）から探す
    // コンソールに、頂点の数・三角形の数・x, y, z の最小と最大が出る
    // Add loading brick.bmp and doodle.bmp here in this episode. Look for images in the same working directory as the model.
    // Rename mesh to teapot_mesh. Check whether all three files loaded: the model and both images.
    // Load the model. Look for the file in the working directory (for F5 in Visual Studio, this is the project folder).
    // Print the vertex count, triangle count, and minimum and maximum x, y, and z values in the console.
    Mesh mesh;
    const bool is_loaded = load_obj("teapot.obj", mesh);

    // 読めなかったときは、背景を赤くして知らせる。理由は、コンソールに出ている
    // If the model cannot be read, turn the background red to show it. The reason is printed in the console.
    const Color background = is_loaded ? from_hex(0x101030) : from_hex(0x801818);

    // この回で、teapot_color は、1色の画像（make_solid_texture）にして貼る。ここに、床と板のメッシュ（make_floor、make_board）も足す
    // ティーポットの色。光が真正面から当たったときの色で、レイトレーサー編 #04 の球と同じずんだ色
    // Turn teapot_color into a one-color image (make_solid_texture) and apply it in this episode. Also add floor and board meshes here (make_floor and make_board).
    // The teapot color when light hits it straight on. It is the same zunda green as the sphere in Ray Tracer #04.
    const Color teapot_color = from_hex(0xA6E68C);

    // この回で、to_light の向きを、手前（-Z）からも少し当たるように変える。(1, 1, 0) だと、カメラのほうを向いた板が、環境光だけの暗い色になる
    // 面から光へ向かう向き。面から見て、右上に光源がある。+X が右、+Y が上。奥行き（Z）は 0 で、カメラの向きと直角
    // 真横から当てると、右上が明るく、左下が暗くなって、陰影がはっきり出る
    // 平行光源なので、どこでも同じ向き。光が進んでくる向きの逆であることに注意（内積の式が欲しいのは、面から光へ向かう向き）
    // In this episode, change to_light so some light also comes from the front (-Z). With (1, 1, 0), the board facing the camera gets only dim ambient light. The light points from the surface to a source above and to the right; +X is right, +Y is up, and Z is 0, perpendicular to the camera direction. Lighting from the side makes the upper right bright and the lower left dark. This directional light has the same direction everywhere and points opposite to the direction light travels; the dot product needs the direction from the surface to the light.
    const Vec3 to_light = normalize(Vec3{1.0f, 1.0f, 0.0f});

    // 透視投影の行列。画面に映る範囲を決める。毎フレーム変わらないので、ループの外で1回だけ作る
    // 縦の視野角は 50 度。ニアは 0.1、ファーは 100。この先の回でも、この値を使う
    // Perspective projection matrix. It sets the visible range. Since it does not change each frame, create it once outside the loop.
    // The vertical field of view is 50 degrees. The near plane is 0.1 and the far plane is 100. We use these values in later episodes too.
    const float aspect = static_cast<float>(canvas.width) / static_cast<float>(canvas.height);
    const Mat4 projection = perspective(to_radians(50.0f), aspect, 0.1f, 100.0f);

    // この回で、カメラを床の上に置く。view を、camera_height（床からの高さ）、camera_distance（床の真ん中からの手前への距離）、camera_tilt（見下ろす角度）で決める形に差し替える
    // 世界全体を傾けて、奥へ押し出す行列。ティーポットを、少し上から見下ろすため（右側の、傾けるほうが先に効く）
    // rotate_x は、プラスの角度だと手前が上がって奥が下がる。見下ろすには、手前を下げて奥を上げたいので、マイナスの角度にする
    // Replace view so we can place the camera above the floor in this episode. Set it with camera_height (height above the floor), camera_distance (distance in front of the floor center), and camera_tilt (angle looking down).
    // A matrix that tilts the whole world and moves it away so we can look down at the teapot a little (the rightmost matrix tilts first).
    // With rotate_x, a positive angle raises the front and lowers the back. To look down, we want the front lower and the back higher, so use a negative angle.
    const Mat4 view = translate(0.0f, 0.0f, 9.5f) * rotate_x(to_radians(-20.0f));

    // 世界の中の位置を、画面の位置にする行列。毎フレーム変わらないので、ここで1回だけ掛け合わせる
    // 法線と光は、この行列を掛ける前の「世界の座標」で計算するので、モデルの動きとは別にしておく
    // A matrix that maps world positions to screen positions. Since it does not change each frame, multiply it once here.
    // Keep it separate from the model motion because normals and light are calculated in world space before applying this matrix.
    const Mat4 view_projection = projection * view;

    // 大きさと位置は、load_obj が出した最小と最大から決める。teapot.obj は、y が 0〜2.43、x が -2.19〜2.68、z が -1.24〜1.24
    // y の真ん中は 1.215。これだけ下げて、ティーポットの真ん中を原点に置く。そうすると、画面の真ん中で回る
    // x の真ん中は 0.25 で、0 から少しずれている（注ぎ口が長いため）。でも、胴の軸が x = 0, z = 0 にあるので、そのまま原点のまわりで回してよい
    // 2 倍にすると、回っても、注ぎ口や取っ手が画面からはみ出さない
    // ほかのモデルを読むときは、ここの値を、そのモデルの最小と最大に合わせて直す
    // Set the size and position from the minimum and maximum values printed by load_obj. For teapot.obj, y ranges from 0 to 2.43, x from -2.19 to 2.68, and z from -1.24 to 1.24.
    // The middle of y is 1.215. Move the model down by that much to put the teapot's center at the origin. It will then rotate around the center of the screen.
    // The middle of x is 0.25, slightly offset from 0 because the spout is long. But the body is centered at x = 0, z = 0, so it can still rotate around the origin.
    // A scale of 2 keeps the spout and handle on screen as the teapot rotates.
    // When loading another model, update these values to match its minimum and maximum coordinates.
    const float center_y = 1.215f;
    const float model_scale = 2.0f;

    // 深度バッファ。画面のピクセル1つにつき、深度を1つ覚えておく。canvas.pixels と同じ数・同じ並び
    // 1.0 は「一番奥」。どんなものを塗っても、これより手前になる
    // Depth buffer. Store one depth value per screen pixel, with the same count and order as canvas.pixels.
    // 1.0 means "farthest back." Every object we draw is closer than that.
    std::vector<float> depth_buffer(canvas.width * canvas.height, 1.0f);

    // true にすると、色の絵の代わりに、深度バッファの中身を白黒で映す
    // When true, show the depth buffer as a grayscale image instead of the color image.
    const bool show_depth = false;

    // この回で、ここ（show_normals と spin_speed）を差し替える
    //   show_uv         … 画像の代わりに、UV を色にして映す切り替え（show_normals の代わり）
    //   show_texture    … 読み込んだ画像を、画面の左上にそのまま並べる切り替え
    //   floor_spin_speed, teapot_spin_speed … 床とティーポットが回る速さ（spin_speed を2つに分ける）
    // true にすると、光の代わりに、面の法線を色にして映す。向きが合っているかを、目で確かめるための表示
    // Replace show_normals and spin_speed here in this episode.
    // show_uv ... A toggle to show UV as color instead of the image (replaces show_normals).
    // show_texture ... A toggle to copy the loaded image to the top left of the screen.
    // floor_spin_speed, teapot_spin_speed ... The rotation speeds of the floor and teapot (split spin_speed into two values).
    // When true, show surface normals as colors instead of using light. This debug view lets us check their directions by eye.
    const bool show_normals = false;

    // ティーポットが回る速さ（1秒あたりのラジアン）。0 にすると止まる。法線の色をじっくり見るときに使う
    // Teapot rotation speed in radians per second. Set it to 0 to stop. Use this to inspect the normal colors.
    const float spin_speed = 0.8f;

    while (canvas.update()) {
        // 起動してからの秒数。角度（ラジアン）に使う
        // Seconds since startup. Use this as the angle in radians.
        const float time = canvas.time;

        // 毎フレーム、背景を塗り直す。前のフレームの絵を消すため
        // Redraw the background every frame to erase the previous frame.
        for (int y = 0; y < canvas.height; y++) {
            for (int x = 0; x < canvas.width; x++) {
                set_pixel(canvas, x, y, background);
            }
        }

        // 深度バッファも、毎フレーム「一番奥」で埋め直す。画面を消すなら、深度も一緒に消す
        // Fill the depth buffer with "farthest back" every frame too. When clearing the screen, clear depth as well.
        std::fill(depth_buffer.begin(), depth_buffer.end(), 1.0f);

        // この回で、ここから draw_mesh までを、床・板・ティーポットの3つを描く書き方に差し替える
        // 床は原点のまわりで回って、板とティーポットは床の上に立つ。ティーポットは、その場で回る。底が y = 0 にあるので、床の上に置くには、動かす量の y は 0 でよい
        // show_texture が true のときは、3D を描かずに、読み込んだ画像を左上に並べる（draw_texture）
        // ティーポットの動き。右から順に、真ん中を原点に動かす、大きくする、回す
        // 回すのを最後にするのは、原点のまわりで回すため。先に回すと、真ん中がずれたまま回ってしまう
        // Replace the code from here through draw_mesh with code that draws the floor, board, and teapot in this episode.
        // The floor rotates around the origin. The board and teapot stand on it, and the teapot spins in place. Its bottom is at y = 0, so the y movement can be 0 to place it on the floor.
        // When show_texture is true, skip the 3D scene and copy the loaded image to the top left (draw_texture).
        // The teapot motion is, from right to left: move its center to the origin, scale it up, then rotate it.
        // Rotate last so the teapot turns around the origin. If we rotate first, its center stays offset while it turns.
        const Mat4 model = rotate_y(time * spin_speed) * scale(model_scale) * translate(0.0f, -center_y, 0.0f);

        draw_mesh(canvas, depth_buffer, mesh, model, view_projection, teapot_color, to_light, show_normals);

        if (show_depth) {
            draw_depth_buffer(canvas, depth_buffer);
        }

        canvas.present();
    }
}
