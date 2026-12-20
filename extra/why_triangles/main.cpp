// 番外編「ゲームは、なぜ三角形でできているのか」の実験用プログラム
// ラスタライザー編 #10 までのレンダラー（深度バッファ、面の向きで明るさを決める光、OBJ の読み込み）を土台にして、三角形の代わりに四角形で描くとどうなるかを確かめる
// 四角形をそのまま塗る fill_quad（エッジ関数を 4 本にしたもの）と、四角形の面を分けて読む OBJ の読み方は、実験のために足したもので、本編には入れない
// 切り替えは、#define ではなく変数（Settings）で行う。長さは、1 を 1 m とする
//
// 場面
//   1 … モデル。家と木の OBJ（house.obj）。面の多くが四角形（f a b c d）で、#09 の読み方のままだと、四角形の面が読み飛ばされて、穴だらけになる。最初はこの場面
//   2 … 四角形 1 枚。床のタイルのような 2 × 2 の正方形。3 番の角（左手前）を持ち上げられる。表はオレンジ、裏は青
//   3 … でこぼこの地面。14 × 14 個の四角形の格子。点の高さを、市松模様に高・低と交互にしてある（卵のパックのような形）
//
// 操作
//   1 2 3 … 場面を切り替える
//   Q     … 場面 2 で、四角形のまま塗る（エッジ関数 4 本）か、三角形 2 つに分けて塗るかを切り替える。最初は三角形 2 つ
//   X     … 三角形に分ける対角線を、0–2 と 1–3 で切り替える。場面 1 では、OBJ を読むときの分け方が変わる（読み直さず、2 通りとも読んである方を使う）
//   W S   … 場面 2 で、3 番の角を持ち上げる・下げる（押している間）。0 から 2.5 まで
//   L     … 場面 1 で、四角形の面を読み飛ばす（#09 のまま）か、三角形に分けて読むかを切り替えて、OBJ を読み直す
//   E     … 三角形（四角形のまま塗るときは四角形）のふちを、線で重ねる。場面 2 では、分けた対角線を黄色で出す
//   F     … 違いを光らせる。三角形のときは、対角線をもう一方にした絵と色が違うピクセルを黄色に。場面 2 で四角形のまま塗るときは、三角形 2 つなら塗れるのに、塗れなかったピクセルを赤に
//   Space … 回すのを止める、動かす
//   ← →   … 回す（止めているときも使える）
//   I     … 今の数字を、コンソールに出す
//   M     … 場面 2 の四角形を、持ち上げる量を 6 通り変えて、それぞれ 360 度（1 度ずつ）回し、形と塗れたピクセルを数えた表を、コンソールに出す
//   R     … 最初の状態に戻す（場面はそのまま）
//   Esc   … 終わる
// 画面の左上の数字。字は高さ 5 ピクセルの自作の文字
//   場面 1 … 上から、読み方（SKIP QUADS は #09 のまま。SPLIT 0-2 / 1-3 は分けて読む）、FACES（f の行の数）、SKIPPED（読み飛ばした行）、TRI（読めた三角形）、PIX（塗ったピクセル）
//   場面 2 … 上から、塗り方（TRIANGLES 0-2 / 1-3 か、QUAD 4 EDGES）、LIFT（持ち上げた量）、OFF（3 番の角の、ほかの 3 つの角が作る平面からの距離）、SHAPE（画面の上での形。CONVEX 凸、CONCAVE へこみ、CROSSED 辺が交差）、MID（真ん中の高さ。四角形のままでは決まらないので ?）、PIX、MISS（四角形のまま塗るとき、三角形 2 つなら塗れるのに塗れなかったピクセル）
//   場面 3 … 上から、分け方、QUADS（四角形の数）、NOT FLAT（4 つの角が同じ平面にない四角形の数）、OFF MAX（その距離の最大）、PIX
//   DIF … F のとき、対角線をもう一方にした絵と、色が違うピクセルの数
//   PIX は、何かが塗られたピクセルの数。同じピクセルを 2 回塗っても 1 つと数える
// 画面の下の小さな四角の印は、今の状態（明るいのが選ばれている）。左から順に、1、2、3、Q（四角形のまま）、X（1–3）、L（分けて読む）、E、F、回っている
// Experiment program for the extra episode "Why Are Games Made of Triangles?"
// It builds on the renderer up to Rasterizer #10 (depth buffer, light that depends on the direction of a face, and OBJ loading), and checks what happens when we draw quads instead of triangles.
// fill_quad, which fills a quad as it is (the triangle fill with 4 edge functions instead of 3), and the OBJ loading that splits quad faces were added for this experiment. They are not part of the main episodes.
// Settings are changed with a variable (Settings), not with #define. 1 unit = 1 m.
//
// Scenes
//   1 ... Model. An OBJ of a house and trees (house.obj). Most faces are quads (f a b c d). With the #09 loader, the quad faces are skipped and the model is full of holes. This is the first scene.
//   2 ... One quad. A 2 x 2 square, like a floor tile. Corner 3 (front left) can be lifted. The front side is orange, and the back side is blue.
//   3 ... Bumpy ground. A grid of 14 x 14 quads. The point heights go high and low in a checkerboard pattern (like an egg carton).
//
// Controls
//   1 2 3 ... Switch scenes.
//   Q     ... In scene 2, switch between filling the quad as it is (4 edge functions) and splitting it into 2 triangles. Starts with 2 triangles.
//   X     ... Switch the diagonal used to split into triangles between 0-2 and 1-3. In scene 1, this changes how the OBJ faces are split (both ways are already loaded, so it does not load again).
//   W S   ... In scene 2, lift or lower corner 3 (while held), from 0 to 2.5.
//   L     ... In scene 1, switch between skipping quad faces (as in #09) and splitting them into triangles, then load the OBJ again.
//   E     ... Draw the edges of the triangles (or of the quad, when it is filled as a quad) as lines. In scene 2, the diagonal used for splitting is yellow.
//   F     ... Light up differences. With triangles, pixels whose color differs from the image with the other diagonal turn yellow. In scene 2, when the quad is filled as a quad, pixels that 2 triangles would fill but the quad did not turn red.
//   Space ... Pause or resume the turning.
//   Left Right ... Turn (also works while paused).
//   I     ... Print the current numbers to the console.
//   M     ... For the quad of scene 2, try 6 lift amounts, turn it through 360 degrees (1 degree at a time) for each, count the shapes and the filled pixels, and print a table to the console.
//   R     ... Go back to the starting state (the scene stays the same).
//   Esc   ... Exit.
// Numbers at the top left of the screen, drawn with custom 5-pixel-high text:
//   Scene 1 ... From the top: how the OBJ was read (SKIP QUADS is the #09 way; SPLIT 0-2 / 1-3 splits the faces), FACES (number of f lines), SKIPPED (skipped lines), TRI (triangles that were read), PIX (filled pixels).
//   Scene 2 ... From the top: how it is filled (TRIANGLES 0-2 / 1-3, or QUAD 4 EDGES), LIFT (how far corner 3 is lifted), OFF (the distance of corner 3 from the plane of the other 3 corners), SHAPE (its shape on the screen: CONVEX, CONCAVE, or CROSSED edges), MID (the height at the middle; ? when filled as a quad, because it is not decided), PIX, MISS (when filled as a quad, pixels that 2 triangles would fill but the quad did not).
//   Scene 3 ... From the top: the diagonal, QUADS (number of quads), NOT FLAT (quads whose 4 corners are not on one plane), OFF MAX (the largest such distance), PIX.
//   DIF ... With F, the number of pixels whose color differs from the image with the other diagonal.
//   PIX is the number of pixels where something was drawn. A pixel drawn twice counts once.
// The small squares at the bottom show the current state (bright means selected). From left to right: 1, 2, 3, Q (as a quad), X (1-3), L (split when loading), E, F, turning.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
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

// 数えたもの（実験のために足した。絵は変わらない）
// Counts (added for this experiment; the image does not change).
struct Stats {
    int quads = 0;  // 四角形のまま塗った数 / Quads filled as quads.
    // 塗った三角形の数（裏を向いて捨てたものは数えない）
    // Triangles filled (not counting ones thrown away for facing backward).
    int triangles = 0;
    long long tested_pixels = 0;  // 囲む四角形の中で、調べたピクセルの数 / Pixels tested inside the bounding rectangles.
    long long edge_tests = 0;  // エッジ関数を計算した回数 / Edge-function evaluations.
    int painted_pixels = 0;  // 何かが塗られたピクセルの数 / Pixels where something was drawn.
};

// a, b, c を頂点とする三角形の中を、color で塗る
// 頂点の x, y は画面のピクセルの位置で、z は w で割ったあとの深度（0 が手前、1 が奥）
// 頂点は、画面の上で時計回りに並べる。反時計回りだと面積がマイナスになり、何も塗られない
// depth_buffer は、ピクセルごとに、今までに塗ったものの中で一番手前の深度を覚えておく表。canvas.pixels と同じ並びで、(x, y) は depth_buffer[y * canvas.width + x]
// Fill the triangle with vertices a, b, and c in color color.
// The vertex x and y values are screen pixel positions, and z is depth after dividing by w (0 is near, 1 is far).
// Order vertices clockwise on screen. A counterclockwise order gives a negative area, so nothing is filled.
// depth_buffer stores the nearest depth drawn so far for each pixel. It uses the same order as canvas.pixels, where (x, y) is depth_buffer[y * canvas.width + x].
void fill_triangle(Canvas& canvas, std::vector<float>& depth_buffer, Vec3 a, Vec3 b, Vec3 c, Color color, Stats& stats) {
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

    // 調べるピクセルの数と、エッジ関数を計算する回数を数える（実験のために足した。絵は変わらない）
    // Count the pixels to test and the edge-function evaluations (added for this experiment; the image does not change).
    const long long tested = static_cast<long long>(max_x - min_x + 1) * static_cast<long long>(max_y - min_y + 1);
    stats.tested_pixels += tested;
    stats.edge_tests += tested * 3;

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

// w で割ってから、画面のピクセルの位置と深度にする。clip は、透視投影まで掛け終わった点
// 返す Vec3 の x, y は画面のピクセルの位置で、z は w で割ったあとの深度（ニアで 0、ファーで 1）
// カメラの後ろ（w が 0 以下）の点は、ここでは正しく扱えない。この実験では、どの場面も、物をカメラの前に置くので、起きない
// Divide by w to get screen pixel positions and depth. clip is the point after perspective projection.
// In the returned Vec3, x and y are screen pixel positions, and z is depth after dividing by w (0 at the near plane, 1 at the far plane).
// Points behind the camera (w <= 0) are not handled correctly here. In this experiment, every scene keeps its objects in front of the camera, so this does not happen.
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

// 4 つの角 a, b, c, d の四角形の中を、四角形のまま color で塗る（実験のために足した塗り方。本編にはない）
// fill_triangle の 3 本のエッジ関数を、4 本にしただけ。4 本の辺の全部で「右側」にあるピクセルを、中とする
// 角は、画面の上で時計回りに並べる。反時計回りだと面積がマイナスになり、何も塗らない（fill_triangle と同じ）
// 4 本の辺で調べるのが正しいのは、画面の上の形が凸（へこみがない）のときだけ。へこんだ形や、辺が交差した形では、欠けたり、塗れなかったりする
// 中の深度は、4 つの角の深度の平均を、どこでも同じに使う。4 つの角が同じ平面にないと、中の深度が 1 つに決まらないため（仮の決め方）
// Fill the quad with corners a, b, c, and d as a quad, in color (a fill added for this experiment; it is not in the main episodes).
// It is fill_triangle with 4 edge functions instead of 3. A pixel is inside when it is on the right side of all 4 edges.
// Order the corners clockwise on screen. Counterclockwise gives a negative area, and nothing is filled (the same as fill_triangle).
// Testing 4 edges is correct only when the shape on screen is convex (has no dent). With a dented shape or crossed edges, parts are missing or nothing is filled.
// Use the average depth of the 4 corners everywhere inside. When the 4 corners are not on one plane, the depth inside is not decided by them (a temporary choice).
void fill_quad(Canvas& canvas, std::vector<float>& depth_buffer, Vec3 a, Vec3 b, Vec3 c, Vec3 d, Color color, Stats& stats) {
    const Vec2 a_xy = to_vec2(a);
    const Vec2 b_xy = to_vec2(b);
    const Vec2 c_xy = to_vec2(c);
    const Vec2 d_xy = to_vec2(d);

    // 四角形の面積の 2 倍。対角線 a–c で 2 つの三角形に分けて、edge_function の値を足す（向きのついた面積）
    // Twice the area of the quad. Split it along diagonal a-c into 2 triangles and add their edge_function values (signed area).
    const float area = edge_function(a_xy, b_xy, c_xy) + edge_function(a_xy, c_xy, d_xy);
    if (area <= 0.0f) {
        return;
    }

    // 4 つの角をぎりぎり囲む四角形を、画面の中に切り詰めてから、整数にする（fill_triangle と同じ）
    // Find the tight rectangle around the 4 corners, clamp it to the screen, then make it integers (the same as fill_triangle).
    const float last_x = static_cast<float>(canvas.width - 1);
    const float last_y = static_cast<float>(canvas.height - 1);
    const float box_min_x = std::clamp(std::min(std::min(a.x, b.x), std::min(c.x, d.x)), 0.0f, last_x);
    const float box_max_x = std::clamp(std::max(std::max(a.x, b.x), std::max(c.x, d.x)), 0.0f, last_x);
    const float box_min_y = std::clamp(std::min(std::min(a.y, b.y), std::min(c.y, d.y)), 0.0f, last_y);
    const float box_max_y = std::clamp(std::max(std::max(a.y, b.y), std::max(c.y, d.y)), 0.0f, last_y);
    const int min_x = static_cast<int>(std::floor(box_min_x));
    const int max_x = static_cast<int>(std::ceil(box_max_x));
    const int min_y = static_cast<int>(std::floor(box_min_y));
    const int max_y = static_cast<int>(std::ceil(box_max_y));

    // 調べるピクセルの数と、エッジ関数を計算する回数を数える（実験のために足した。絵は変わらない）
    // Count the pixels to test and the edge-function evaluations (added for this experiment; the image does not change).
    const long long tested = static_cast<long long>(max_x - min_x + 1) * static_cast<long long>(max_y - min_y + 1);
    stats.tested_pixels += tested;
    stats.edge_tests += tested * 4;

    // 4 本の辺が、上の辺か左の辺か。辺を共有する隣の四角形と、ちょうど 1 回ずつ塗り分けるため（#04 の塗りのルール）
    // Whether each of the 4 edges is a top or left edge, so a pixel on an edge shared with a neighbor is filled exactly once (the fill rule from #04).
    const bool top_left0 = is_top_left(a_xy, b_xy);
    const bool top_left1 = is_top_left(b_xy, c_xy);
    const bool top_left2 = is_top_left(c_xy, d_xy);
    const bool top_left3 = is_top_left(d_xy, a_xy);

    const float depth = (a.z + b.z + c.z + d.z) * 0.25f;

    for (int y = min_y; y <= max_y; y++) {
        for (int x = min_x; x <= max_x; x++) {
            const Vec2 p = {static_cast<float>(x) + 0.5f, static_cast<float>(y) + 0.5f};
            const float e0 = edge_function(a_xy, b_xy, p);
            const float e1 = edge_function(b_xy, c_xy, p);
            const float e2 = edge_function(c_xy, d_xy, p);
            const float e3 = edge_function(d_xy, a_xy, p);
            if (covers(e0, top_left0) && covers(e1, top_left1) && covers(e2, top_left2) && covers(e3, top_left3)) {
                const int index = y * canvas.width + x;
                if (depth < depth_buffer[index]) {
                    depth_buffer[index] = depth;
                    set_pixel(canvas, x, y, color);
                }
            }
        }
    }
}

// 四角形の集まり。頂点の位置の並びと、四角形の角の番号の並びを、別々に持つ（Mesh の四角形版。この実験のために足した）
// 四角形のまま持っておいて、塗るときに、四角形のまま塗るか、三角形 2 つに分けるかを選ぶ
// A collection of quads. Store the vertex positions and the corner numbers of each quad separately (a quad version of Mesh, added for this experiment).
// Keep them as quads, and choose when drawing whether to fill each one as a quad or split it into 2 triangles.
struct QuadMesh {
    std::vector<Vec3> positions;  // 頂点の位置 / Vertex positions.
    // 4 つで 1 つの四角形。positions の何番目の頂点を使うかの番号（0 から数える）。角は、表から見て時計回り
    // One quad made from 4 vertex numbers into positions (counting from 0). The corners go clockwise seen from the front.
    std::vector<int> corners;
};

// 1 枚の四角形。床のタイルのように、x と z に広がる 2 × 2 の正方形
// 角の番号は、上から見て、0 が左奥、1 が右奥、2 が右手前、3 が左手前（時計回り）。3 番の角だけを、lift だけ上へ持ち上げる
// lift が 0 なら、4 つの角は同じ平面（y = 0）にある。0 でなければ、3 番の角だけが、ほかの 3 つの角の平面から浮く
// One quad: a 2 x 2 square spread over x and z, like a floor tile.
// Seen from above, corner 0 is back left, 1 is back right, 2 is front right, and 3 is front left (clockwise). Only corner 3 is lifted up by lift.
// When lift is 0, the 4 corners are on one plane (y = 0). Otherwise, only corner 3 leaves the plane of the other 3 corners.
QuadMesh make_quad(float lift) {
    QuadMesh mesh;
    mesh.positions = {
        Vec3{-1.0f, 0.0f, 1.0f},
        Vec3{1.0f, 0.0f, 1.0f},
        Vec3{1.0f, 0.0f, -1.0f},
        Vec3{-1.0f, lift, -1.0f},
    };
    mesh.corners = {0, 1, 2, 3};
    return mesh;
}

// でこぼこの地面の大きさ。一辺のマスの数、1 マスの大きさ、市松の高・低の差の半分
// Size of the bumpy ground: cells per side, cell size, and half the difference between the high and low points of the checkerboard.
const int terrain_cells = 14;
const float terrain_cell_size = 0.6f;
const float terrain_bump = 0.25f;

// 地面の格子の点 (i, j) の高さ。市松模様に、高い点と低い点を交互に置き、ゆるい起伏を足す
// 決まった式で決まるので、何度作っても同じ地面になる
// The height of grid point (i, j) on the ground. High and low points alternate in a checkerboard pattern, and gentle hills are added.
// It comes from a fixed formula, so the ground is the same every time.
float terrain_height(int i, int j) {
    const float checker = ((i + j) % 2 == 0) ? terrain_bump : -terrain_bump;
    const float hills = 0.5f * std::sin(static_cast<float>(i) * 0.45f) * std::cos(static_cast<float>(j) * 0.35f);
    return checker + hills;
}

// でこぼこの地面。terrain_cells × terrain_cells 個の四角形の格子
// 1 つのマスの角の番号は、make_quad と同じ並び（上から見て、0 が左奥、1 が右奥、2 が右手前、3 が左手前）
// Bumpy ground: a grid of terrain_cells x terrain_cells quads.
// The corner numbers of each cell are in the same order as make_quad (seen from above: 0 back left, 1 back right, 2 front right, 3 front left).
QuadMesh make_terrain() {
    QuadMesh mesh;
    const int points = terrain_cells + 1;
    const float half = terrain_cell_size * static_cast<float>(terrain_cells) * 0.5f;
    for (int j = 0; j < points; j++) {
        for (int i = 0; i < points; i++) {
            const float x = static_cast<float>(i) * terrain_cell_size - half;
            const float z = static_cast<float>(j) * terrain_cell_size - half;
            mesh.positions.push_back(Vec3{x, terrain_height(i, j), z});
        }
    }
    for (int j = 0; j < terrain_cells; j++) {
        for (int i = 0; i < terrain_cells; i++) {
            const int front_left = j * points + i;
            const int front_right = front_left + 1;
            const int back_left = front_left + points;
            const int back_right = back_left + 1;
            mesh.corners.push_back(back_left);
            mesh.corners.push_back(back_right);
            mesh.corners.push_back(front_right);
            mesh.corners.push_back(front_left);
        }
    }
    return mesh;
}

// 三角形の集まり。#09 の Mesh に、三角形ごとの「もとの面の番号」を足したもの
// A collection of triangles: the Mesh from #09, plus the number of the original face for each triangle.
struct Mesh {
    std::vector<Vec3> positions;  // 頂点の位置 / Vertex positions.
    // 3つで1つの三角形。positions の何番目の頂点を使うかの番号（0 から数える）
    // One triangle made from three vertex indices into positions (counting from 0).
    std::vector<int> indices;
    // 三角形ごとに、OBJ の何番目の面（f の行）から作ったか。面ごとに色を変えるため。四角形を 2 つに分けると、2 つの三角形は同じ番号になる
    // For each triangle, which face (f line) of the OBJ it came from. Used to color each face. When a quad is split in 2, both triangles get the same number.
    std::vector<int> faces;
};

// OBJ を読んだときに数えたもの
// Counts made while loading an OBJ.
struct ObjCounts {
    int face_lines = 0;  // f の行の数（面の数） / Number of f lines (faces).
    int skipped_lines = 0;  // 読み飛ばした行の数 / Number of skipped lines.
};

// OBJ ファイルを読んで、mesh に入れる。読めたら true
// split_polygons が false なら、#09 と同じ読み方。番号がちょうど 3 つの f の行（三角形）だけを読み、四角形（4 つ）などの行は、数だけ数えて飛ばす
// split_polygons が true なら、番号が 3 つ以上の f の行を、全部読む。4 つ以上なら、1 つの角から扇のように、三角形に分ける
// 扇の要（かなめ）の角は、diagonal が 0 なら 0 番、1 なら 1 番。四角形なら、それぞれ対角線 0–2、1–3 で分けることになる
// Read an OBJ file into mesh. Return true if it was read.
// When split_polygons is false, read it the same way as #09: read only f lines with exactly 3 numbers (triangles), and count and skip lines with 4 numbers (quads) or more.
// When split_polygons is true, read every f line with 3 or more numbers. With 4 or more, split the face into triangles like a fan from one corner.
// The corner at the center of the fan is corner 0 when diagonal is 0, and corner 1 when it is 1. For a quad, this splits it along diagonal 0-2 or 1-3.
bool load_obj(const char* path, bool split_polygons, int diagonal, Mesh& mesh, ObjCounts& counts) {
    mesh = Mesh{};
    counts = ObjCounts{};
    std::ifstream file(path);
    if (!file) {
        std::printf("cannot open: %s\n", path);
        std::printf("run it from Visual Studio (F5), or set the working directory to the folder that has the model file\n");
        return false;
    }

    std::string line;
    while (std::getline(file, line)) {
        // 1行を、空白で区切って読めるようにする。最初の言葉で、何の行かが決まる（#09 と同じ）
        // Read one space-separated line. The first word tells what kind of line it is (the same as #09).
        std::istringstream in(line);
        std::string head;
        in >> head;

        if (head == "v") {
            Vec3 p = {};
            in >> p.x >> p.y >> p.z;
            if (in.fail()) {
                counts.skipped_lines++;
                continue;
            }
            mesh.positions.push_back(p);
        } else if (head == "f") {
            const int face = counts.face_lines;
            counts.face_lines++;

            // 行にある番号を、読めるだけ読む。数でないもの（"1/2/3" の形など）が混ざっていたら、そこで止まる
            // Read as many numbers as the line has. Stop at anything that is not a number (such as the form "1/2/3").
            std::vector<int> numbers;
            int number = 0;
            while (in >> number) {
                numbers.push_back(number);
            }
            const bool read_to_end = in.eof();
            const int count = static_cast<int>(numbers.size());

            // #09 の読み方は、ちょうど 3 つだけ。分けて読むときは、3 つ以上ならよい。どちらも、最後まで読めた行だけを使う
            // The #09 way accepts exactly 3. When splitting, 3 or more is fine. Either way, use only lines that were read to the end.
            const bool usable = read_to_end && (split_polygons ? count >= 3 : count == 3);
            if (!usable) {
                counts.skipped_lines++;
                continue;
            }

            // 扇のように分ける。要の角 start から、隣どうしの 2 つの角と組んで、三角形を作っていく。角が 3 つなら、三角形 1 つだけ
            // OBJ の番号は 1 から始まる。配列の番号は 0 から
            // Split like a fan. Starting from the center corner start, make triangles with each pair of neighboring corners. With 3 corners, this makes just 1 triangle.
            // OBJ numbers start at 1. Array numbers start at 0.
            const int start = (count > 3) ? diagonal : 0;
            for (int k = 1; k + 1 < count; k++) {
                mesh.indices.push_back(numbers[start] - 1);
                mesh.indices.push_back(numbers[(start + k) % count] - 1);
                mesh.indices.push_back(numbers[(start + k + 1) % count] - 1);
                mesh.faces.push_back(face);
            }
        }
    }

    const int triangle_count = static_cast<int>(mesh.indices.size() / 3);
    std::printf("loaded: %s (%s)\n", path, split_polygons ? (diagonal == 0 ? "split faces with 4 or more corners, diagonal 0-2" : "split faces with 4 or more corners, diagonal 1-3") : "only triangles, the same as #09");
    std::printf("  vertices %d, faces (f lines) %d, triangles %d\n", static_cast<int>(mesh.positions.size()), counts.face_lines, triangle_count);
    if (counts.skipped_lines > 0) {
        std::printf("  skipped lines: %d (only \"v x y z\" and \"f a b c\" are supported)\n", counts.skipped_lines);
    }
    if (mesh.positions.empty() || mesh.indices.empty()) {
        std::printf("no triangles in: %s\n", path);
        return false;
    }
    return true;
}

// 面の番号から、色を作る。#09 の triangle_color と同じ式（番号が 1 つ違うだけで、色が大きく変わる）
// ここでは三角形ではなく、OBJ の面（f の行）の番号から作る。四角形を三角形 2 つに分けても、2 つは同じ色になる
// Make a color from a face number. The same formula as triangle_color in #09 (one number apart gives a very different color).
// Here it uses the number of the OBJ face (f line), not the triangle. When a quad is split into 2 triangles, both get the same color.
Color face_color(int index) {
    const int r = 50 + (index * 97) % 206;
    const int g = 50 + (index * 61 + 40) % 206;
    const int b = 50 + (index * 29 + 90) % 206;
    return Color{static_cast<uint8_t>(r), static_cast<uint8_t>(g), static_cast<uint8_t>(b)};
}

// 三角形 a, b, c の法線。#10 と同じ。画面の上で時計回りに並んだ三角形（表）では、この順番で取ると、外へ向く
// Normal for triangle a, b, c. The same as #10. For a clockwise triangle on screen (front-facing), this order points outward.
Vec3 face_normal(Vec3 a, Vec3 b, Vec3 c) {
    return normalize(cross(b - a, c - a));
}

// ランバートの式で、面の明るさを決めて、色に掛ける。#10 と同じ形（環境光は 0.25）
// Find the brightness of a face with Lambert's formula and apply it to the color. The same form as #10 (ambient light is 0.25).
Color shade(Color base_color, Vec3 normal, Vec3 to_light) {
    const float diffuse = std::max(0.0f, dot(normal, to_light));
    const float ambient = 0.25f;
    return scale_color(base_color, ambient + (1.0f - ambient) * diffuse);
}

// 三角形 1 つを、面の向きで明るさを決めて塗る。sa, sb, sc は画面の位置と深度、wa, wb, wc は世界の中の位置
// two_sided が false なら、裏を向いた三角形は捨てる（背面カリング。#08 と同じ）
// two_sided が true なら、裏を向いた三角形も、角の順番を入れ替えて、back_color で塗る。1 枚の四角形を折り曲げると、片方の三角形の裏が見えることがあるため
// Fill one triangle with a brightness that depends on the direction of its face. sa, sb, sc are screen positions and depths; wa, wb, wc are positions in the world.
// When two_sided is false, throw away triangles that face backward (back-face culling, the same as #08).
// When two_sided is true, also fill backward triangles in back_color, with the corner order swapped. When one quad is bent, we may see the back of one of its triangles.
void draw_lit_triangle(Canvas& canvas, std::vector<float>& depth_buffer, Vec3 sa, Vec3 sb, Vec3 sc, Vec3 wa, Vec3 wb, Vec3 wc, Color front_color, Color back_color, Vec3 to_light, bool two_sided, Stats& stats) {
    const float area = edge_function(to_vec2(sa), to_vec2(sb), to_vec2(sc));
    if (area > 0.0f) {
        fill_triangle(canvas, depth_buffer, sa, sb, sc, shade(front_color, face_normal(wa, wb, wc), to_light), stats);
        stats.triangles++;
    } else if (area < 0.0f && two_sided) {
        // 裏の法線は、表の法線の反対向き。角の順番を入れ替えると、外積の向きも逆になる
        // The back normal points opposite to the front normal. Swapping the corner order also reverses the cross product.
        fill_triangle(canvas, depth_buffer, sa, sc, sb, shade(back_color, face_normal(wa, wc, wb), to_light), stats);
        stats.triangles++;
    }
}

// 頂点を全部、世界の中の位置と、画面の位置・深度にする（#10 の draw_mesh の最初と同じ）
// Convert every vertex to its position in the world and its screen position and depth (the same as the start of draw_mesh in #10).
void place_vertices(const Canvas& canvas, const std::vector<Vec3>& positions, const Mat4& model, const Mat4& view_projection, std::vector<Vec3>& world, std::vector<Vec3>& screen) {
    world.clear();
    screen.clear();
    for (const Vec3& p : positions) {
        const Vec4 placed = model * Vec4{p.x, p.y, p.z, 1.0f};
        world.push_back(Vec3{placed.x, placed.y, placed.z});
        screen.push_back(to_screen(canvas, view_projection * placed));
    }
}

// QuadMesh の四角形を、1 つずつ塗る
// split が true なら、三角形 2 つに分けて塗る。diagonal が 0 なら対角線 0–2（三角形 0,1,2 と 0,2,3）、1 なら対角線 1–3（三角形 1,2,3 と 1,3,0）
// split が false なら、四角形のまま fill_quad で塗る（エッジ関数 4 本）
// 四角形のままのときの明るさは、2 本の対角線（0 → 2 と 1 → 3）の外積を法線にして決める。4 つの角が同じ平面にあれば、面の法線と同じ向きになる
// 同じ平面にないと、面の向きが 1 つに決まらないので、これは仮の決め方
// Fill each quad of a QuadMesh.
// When split is true, split it into 2 triangles. With diagonal 0, split along diagonal 0-2 (triangles 0,1,2 and 0,2,3); with 1, along diagonal 1-3 (triangles 1,2,3 and 1,3,0).
// When split is false, fill it as a quad with fill_quad (4 edge functions).
// For a quad, use the cross product of its 2 diagonals (0 -> 2 and 1 -> 3) as the normal. When the 4 corners are on one plane, it points the same way as the face normal.
// When they are not, the direction of the face is not decided, so this is a temporary choice.
void draw_quad_mesh(Canvas& canvas, std::vector<float>& depth_buffer, const QuadMesh& mesh, const Mat4& model, const Mat4& view_projection, bool split, int diagonal, Color front_color, Color back_color, Vec3 to_light, bool two_sided, Stats& stats) {
    std::vector<Vec3> world;
    std::vector<Vec3> screen;
    place_vertices(canvas, mesh.positions, model, view_projection, world, screen);

    const int quad_count = static_cast<int>(mesh.corners.size() / 4);
    for (int q = 0; q < quad_count; q++) {
        const int k[4] = {mesh.corners[q * 4], mesh.corners[q * 4 + 1], mesh.corners[q * 4 + 2], mesh.corners[q * 4 + 3]};
        if (split) {
            // 対角線 0–2 なら、角 0 を要にして (0, 1, 2) と (0, 2, 3)。対角線 1–3 なら、角 1 を要にして (1, 2, 3) と (1, 3, 0)
            // For diagonal 0-2, use corner 0 as the center: (0, 1, 2) and (0, 2, 3). For diagonal 1-3, use corner 1: (1, 2, 3) and (1, 3, 0).
            const int s = diagonal;
            for (int t = 0; t < 2; t++) {
                const int i0 = k[s];
                const int i1 = k[(s + 1 + t) % 4];
                const int i2 = k[(s + 2 + t) % 4];
                draw_lit_triangle(canvas, depth_buffer, screen[i0], screen[i1], screen[i2], world[i0], world[i1], world[i2], front_color, back_color, to_light, two_sided, stats);
            }
        } else {
            const Vec3 a = screen[k[0]];
            const Vec3 b = screen[k[1]];
            const Vec3 c = screen[k[2]];
            const Vec3 d = screen[k[3]];
            const float area = edge_function(to_vec2(a), to_vec2(b), to_vec2(c)) + edge_function(to_vec2(a), to_vec2(c), to_vec2(d));
            const Vec3 normal = normalize(cross(world[k[2]] - world[k[0]], world[k[3]] - world[k[1]]));
            if (area > 0.0f) {
                fill_quad(canvas, depth_buffer, a, b, c, d, shade(front_color, normal, to_light), stats);
                stats.quads++;
            } else if (area < 0.0f && two_sided) {
                // 裏から見ているときは、角の順番を逆にして（a, d, c, b）、時計回りにしてから塗る
                // When seen from the back, reverse the corner order (a, d, c, b) to make it clockwise, then fill it.
                fill_quad(canvas, depth_buffer, a, d, c, b, shade(back_color, normal * -1.0f, to_light), stats);
                stats.quads++;
            }
        }
    }
}

// mesh の三角形を、1つずつ塗る。裏を向いた三角形は、塗らずに捨てる。色は、もとの面ごとに変える（#10 の draw_mesh と同じ流れ）
// Fill each triangle in mesh. Throw away triangles that face backward. Each original face gets its own color (the same flow as draw_mesh in #10).
void draw_mesh(Canvas& canvas, std::vector<float>& depth_buffer, const Mesh& mesh, const Mat4& model, const Mat4& view_projection, Vec3 to_light, Stats& stats) {
    std::vector<Vec3> world;
    std::vector<Vec3> screen;
    place_vertices(canvas, mesh.positions, model, view_projection, world, screen);

    const int vertex_count = static_cast<int>(mesh.positions.size());
    const int triangle_count = static_cast<int>(mesh.indices.size() / 3);
    for (int i = 0; i < triangle_count; i++) {
        const int ia = mesh.indices[i * 3];
        const int ib = mesh.indices[i * 3 + 1];
        const int ic = mesh.indices[i * 3 + 2];

        // ファイルは外から来るものなので、壊れているかもしれない。番号が頂点の外を指していたら、その三角形は飛ばす（#09 と同じ）
        // Files come from outside the program and may be broken. If a number points outside the vertex list, skip that triangle (the same as #09).
        if (ia < 0 || ia >= vertex_count || ib < 0 || ib >= vertex_count || ic < 0 || ic >= vertex_count) {
            continue;
        }

        const Color color = face_color(mesh.faces[i]);
        draw_lit_triangle(canvas, depth_buffer, screen[ia], screen[ib], screen[ic], world[ia], world[ib], world[ic], color, color, to_light, false, stats);
    }
}

// 何かが塗られたピクセルの数。深度バッファが「一番奥」（1.0）のままでないところを数える。同じピクセルを 2 回塗っても 1 つ
// The number of pixels where something was drawn: count where the depth buffer is no longer "farthest" (1.0). A pixel drawn twice counts once.
int count_painted(const std::vector<float>& depth_buffer) {
    int count = 0;
    for (float depth : depth_buffer) {
        if (depth < 1.0f) {
            count++;
        }
    }
    return count;
}

// 画面の上で、線分 p0–p1 と p2–p3 が交わるか。それぞれの線分の両端が、もう一方の線の反対側にあれば、交わっている
// Whether segments p0-p1 and p2-p3 cross on the screen. They cross when the two ends of each segment are on opposite sides of the other line.
bool segments_cross(Vec2 p0, Vec2 p1, Vec2 p2, Vec2 p3) {
    const float d0 = edge_function(p2, p3, p0);
    const float d1 = edge_function(p2, p3, p1);
    const float d2 = edge_function(p0, p1, p2);
    const float d3 = edge_function(p0, p1, p3);
    return d0 * d1 < 0.0f && d2 * d3 < 0.0f;
}

// 画面の上での四角形の形。凸（へこみがない）、へこみがある、辺が交差している（ちょうちょの形）
// The shape of a quad on the screen: convex (no dent), concave (has a dent), or crossed (edges cross, like a bow tie).
const int shape_convex = 0;
const int shape_concave = 1;
const int shape_crossed = 2;

// 画面の上の 4 つの角 a, b, c, d から、形を調べる
// 向かい合う辺（a–b と c–d、b–c と d–a）が交われば、交差。そうでなければ、角ごとに曲がる向き（右か左か）を調べ、全部そろっていれば凸
// Find the shape from the 4 corners a, b, c, d on the screen.
// If opposite edges (a-b and c-d, or b-c and d-a) cross, it is crossed. Otherwise check which way it turns at each corner (right or left); if all turn the same way, it is convex.
int classify_shape(Vec2 a, Vec2 b, Vec2 c, Vec2 d) {
    if (segments_cross(a, b, c, d) || segments_cross(b, c, d, a)) {
        return shape_crossed;
    }
    const Vec2 p[4] = {a, b, c, d};
    int right_turns = 0;
    int left_turns = 0;
    for (int k = 0; k < 4; k++) {
        const float turn = edge_function(p[(k + 3) % 4], p[k], p[(k + 1) % 4]);
        if (turn > 0.0f) {
            right_turns++;
        } else if (turn < 0.0f) {
            left_turns++;
        }
    }
    if (right_turns == 0 || left_turns == 0) {
        return shape_convex;
    }
    return shape_concave;
}

const char* shape_name(int shape) {
    if (shape == shape_convex) {
        return "CONVEX";
    }
    if (shape == shape_concave) {
        return "CONCAVE";
    }
    return "CROSSED";
}

// 4 つめの点 d の、ほかの 3 点 a, b, c が作る平面からの距離（符号つき）。0 なら、4 点は同じ平面にある
// 3 点 a, b, c を通る平面は、必ず 1 つに決まる。法線（外積）の向きに、d がどれだけ離れているかを、内積で測る
// The signed distance of the 4th point d from the plane made by the other 3 points a, b, c. When it is 0, the 4 points are on one plane.
// There is always exactly one plane through 3 points a, b, c. Measure with a dot product how far d is along the normal (cross product).
float plane_distance(Vec3 a, Vec3 b, Vec3 c, Vec3 d) {
    const Vec3 n = cross(b - a, c - a);
    const float n_length = length(n);
    if (n_length == 0.0f) {
        return 0.0f;
    }
    return dot(d - a, n) / n_length;
}

// 切り替えられる設定
// Settings that can be switched.
struct Settings {
    int scene = 1;  // 1 モデル、2 四角形 1 枚、3 でこぼこの地面 / 1 model, 2 one quad, 3 bumpy ground.
    // 場面 2：三角形 2 つに分ける。false なら四角形のまま塗る
    // Scene 2: split into 2 triangles. false fills it as a quad.
    bool split = true;
    int diagonal = 0;  // 0 なら対角線 0–2、1 なら 1–3 で分ける / 0 splits along diagonal 0-2, and 1 along 1-3.
    // 場面 1：四角形の面を分けて読む。false なら #09 のまま読み飛ばす
    // Scene 1: split quad faces when loading. false skips them as in #09.
    bool split_on_load = false;
    float lift = 0.0f;  // 場面 2：3 番の角を持ち上げる量 / Scene 2: how far corner 3 is lifted.
    float angle = 0.0f;  // 回す角度（ラジアン） / Turning angle, in radians.
    bool show_edges = false;  // E
    bool show_difference = false;  // F
    bool rotating = true;  // Space
};

// 描くもの全部
// Everything to draw.
struct World {
    QuadMesh quad;  // 場面 2 / Scene 2.
    QuadMesh terrain;  // 場面 3 / Scene 3.
    Mesh model[2];  // 場面 1。対角線 0–2 で分けたものと、1–3 で分けたもの / Scene 1, split along diagonal 0-2 and along 1-3.
    ObjCounts model_counts;
    bool model_loaded = false;
};

// 場面 1 のモデルを、今の読み方で読み直す。対角線は 2 通りとも読んでおく。X では、読み直さずに、使う方を切り替えるだけにするため。F で比べるときにも使う
// Load the scene 1 model again with the current way of reading. Read it with both diagonals, so X only switches which one is used without loading again. F also uses both to compare.
void load_model(World& world, const Settings& settings) {
    ObjCounts other_counts;
    world.model_loaded = load_obj("house.obj", settings.split_on_load, settings.diagonal, world.model[settings.diagonal], world.model_counts);
    load_obj("house.obj", settings.split_on_load, 1 - settings.diagonal, world.model[1 - settings.diagonal], other_counts);
}

// 場面ごとの、物の置き方（model）と、世界を画面に映す行列（view_projection）
// 物は、y 軸のまわりに angle だけ回す。カメラは、少し上から見下ろす（#09 と同じ作り方。rotate_x のマイナスで、手前を下げて奥を上げる）
// For each scene, the matrix that places the object (model) and the matrix that maps the world to the screen (view_projection).
// Turn the object by angle around the y axis. The camera looks down a little from above (the same way as #09: a negative rotate_x lowers the front and raises the back).
void scene_matrices(const Settings& settings, const Mat4& projection, Mat4& model, Mat4& view_projection) {
    const Mat4 spin = rotate_y(settings.angle);
    if (settings.scene == 1) {
        // house.obj は、y が 0〜2.9。真ん中の高さ 1.45 だけ下げて、真ん中で回す
        // In house.obj, y goes from 0 to 2.9. Move it down by the middle height 1.45 so it turns around its middle.
        model = spin * translate(0.0f, -1.45f, 0.0f);
        view_projection = projection * translate(0.0f, 0.0f, 7.5f) * rotate_x(to_radians(-25.0f));
    } else if (settings.scene == 2) {
        model = spin;
        view_projection = projection * translate(0.0f, 0.0f, 5.0f) * rotate_x(to_radians(-35.0f));
    } else {
        model = spin;
        view_projection = projection * translate(0.0f, 0.0f, 13.5f) * rotate_x(to_radians(-45.0f));
    }
}

// 光の向き（面から光へ向かう向き）。左上の手前から当てる
// The light direction (from a surface toward the light). It shines from the upper left, in front.
const Vec3 to_light = normalize(Vec3{-0.6f, 1.0f, -0.5f});

// 今の場面を描く。split と diagonal は、settings の代わりに使う（F で、もう一方の絵を描くため）
// 場面 1 と 3 は、いつも三角形で描く。四角形のまま塗れるのは、場面 2 だけ
// Draw the current scene. Use split and diagonal instead of the values in settings (so F can draw the other image).
// Scenes 1 and 3 are always drawn with triangles. Only scene 2 can be filled as a quad.
void render(Canvas& canvas, std::vector<float>& depth_buffer, const World& world, const Settings& settings, const Mat4& projection, bool split, int diagonal, Stats& stats) {
    stats = Stats{};

    // 読めなかったときは、背景を赤くして知らせる。理由は、コンソールに出ている（#09 と同じ）
    // If the model could not be read, turn the background red. The reason is printed in the console (the same as #09).
    const bool failed = settings.scene == 1 && !world.model_loaded;
    const Color background = failed ? from_hex(0x801818) : from_hex(0x101030);
    for (int y = 0; y < canvas.height; y++) {
        for (int x = 0; x < canvas.width; x++) {
            set_pixel(canvas, x, y, background);
        }
    }
    std::fill(depth_buffer.begin(), depth_buffer.end(), 1.0f);

    Mat4 model = identity();
    Mat4 view_projection = identity();
    scene_matrices(settings, projection, model, view_projection);
    if (settings.scene == 1) {
        draw_mesh(canvas, depth_buffer, world.model[diagonal], model, view_projection, to_light, stats);
    } else if (settings.scene == 2) {
        // 1 枚の四角形は、裏も見えるように、両面を塗る。表はオレンジ、裏は青
        // Fill both sides of the single quad so its back can be seen too. The front is orange, and the back is blue.
        draw_quad_mesh(canvas, depth_buffer, world.quad, model, view_projection, split, diagonal, from_hex(0xF0A040), from_hex(0x5080E0), to_light, true, stats);
    } else {
        draw_quad_mesh(canvas, depth_buffer, world.terrain, model, view_projection, true, diagonal, from_hex(0x7CC050), from_hex(0x7CC050), to_light, false, stats);
    }
    stats.painted_pixels = count_painted(depth_buffer);
}

// 三角形のふちを、線で重ねる（E）。裏を向いたものは描かない（場面 2 は両面）
// 場面 2 では、四角形のふちを白で、分けた対角線を黄色で描く。四角形のまま塗るときは、対角線を描かない
// Draw the edges of the triangles as lines (E). Skip ones that face backward (scene 2 draws both sides).
// In scene 2, draw the edges of the quad in white and the diagonal used for splitting in yellow. When filled as a quad, do not draw a diagonal.
void draw_edges(Canvas& canvas, const World& world, const Settings& settings, const Mat4& projection) {
    Mat4 model = identity();
    Mat4 view_projection = identity();
    scene_matrices(settings, projection, model, view_projection);
    const Color white = from_hex(0xF0F0F0);
    const Color yellow = from_hex(0xFFE000);
    std::vector<Vec3> world_positions;
    std::vector<Vec3> screen;

    if (settings.scene == 1) {
        const Mesh& mesh = world.model[settings.diagonal];
        place_vertices(canvas, mesh.positions, model, view_projection, world_positions, screen);
        const int vertex_count = static_cast<int>(mesh.positions.size());
        const int triangle_count = static_cast<int>(mesh.indices.size() / 3);
        for (int i = 0; i < triangle_count; i++) {
            const int ia = mesh.indices[i * 3];
            const int ib = mesh.indices[i * 3 + 1];
            const int ic = mesh.indices[i * 3 + 2];
            if (ia < 0 || ia >= vertex_count || ib < 0 || ib >= vertex_count || ic < 0 || ic >= vertex_count) {
                continue;
            }
            const Vec2 a = to_vec2(screen[ia]);
            const Vec2 b = to_vec2(screen[ib]);
            const Vec2 c = to_vec2(screen[ic]);
            if (edge_function(a, b, c) <= 0.0f) {
                continue;
            }
            draw_line(canvas, a, b, white);
            draw_line(canvas, b, c, white);
            draw_line(canvas, c, a, white);
        }
        return;
    }

    const QuadMesh& mesh = (settings.scene == 2) ? world.quad : world.terrain;
    const bool split = (settings.scene == 2) ? settings.split : true;
    place_vertices(canvas, mesh.positions, model, view_projection, world_positions, screen);
    const int quad_count = static_cast<int>(mesh.corners.size() / 4);
    for (int q = 0; q < quad_count; q++) {
        Vec2 p[4] = {};
        for (int k = 0; k < 4; k++) {
            p[k] = to_vec2(screen[mesh.corners[q * 4 + k]]);
        }
        if (settings.scene == 3) {
            // 地面は、分けた三角形ごとに、表を向いているものだけ描く
            // For the ground, draw only the triangles that face forward.
            const int s = settings.diagonal;
            for (int t = 0; t < 2; t++) {
                const Vec2 a = p[s];
                const Vec2 b = p[(s + 1 + t) % 4];
                const Vec2 c = p[(s + 2 + t) % 4];
                if (edge_function(a, b, c) > 0.0f) {
                    draw_line(canvas, a, b, white);
                    draw_line(canvas, b, c, white);
                    draw_line(canvas, c, a, white);
                }
            }
            continue;
        }
        for (int k = 0; k < 4; k++) {
            draw_line(canvas, p[k], p[(k + 1) % 4], white);
        }
        if (split) {
            draw_line(canvas, p[settings.diagonal], p[settings.diagonal + 2], yellow);
        }
    }
}

// 高さ 5 ピクセルの小さな文字。幅は 3 ピクセルが基本で、M と W は 5、N は 4。# のところが点く。数字と、画面に出す言葉に使う字だけ
// 外のフォントや Windows の文字の描き方は使わず、ここに持っておく（番外編「ガードバンド」と同じ字に、足りない字を足した）
// A small bitmap font, 5 pixels tall. Most characters are 3 pixels wide; M and W are 5, and N is 4. The # marks are lit. It includes only digits and the characters used for on-screen text.
// Keep the glyphs here instead of using external fonts or Windows text rendering (the same characters as the extra episode "Guard Band", plus the missing ones).
struct Glyph {
    char character;
    const char* rows[5];
};

const Glyph glyphs[] = {
    {'0', {"###", "# #", "# #", "# #", "###"}},
    {'1', {" # ", "## ", " # ", " # ", "###"}},
    {'2', {"###", "  #", "###", "#  ", "###"}},
    {'3', {"###", "  #", "###", "  #", "###"}},
    {'4', {"# #", "# #", "###", "  #", "  #"}},
    {'5', {"###", "#  ", "###", "  #", "###"}},
    {'6', {"###", "#  ", "###", "# #", "###"}},
    {'7', {"###", "  #", "  #", "  #", "  #"}},
    {'8', {"###", "# #", "###", "# #", "###"}},
    {'9', {"###", "# #", "###", "  #", "###"}},
    {'.', {" ", " ", " ", " ", "#"}},
    {'-', {"   ", "   ", "###", "   ", "   "}},
    {'?', {"###", "  #", " ##", "   ", " # "}},
    {'A', {" # ", "# #", "###", "# #", "# #"}},
    {'C', {"###", "#  ", "#  ", "#  ", "###"}},
    {'D', {"## ", "# #", "# #", "# #", "## "}},
    {'E', {"###", "#  ", "###", "#  ", "###"}},
    {'F', {"###", "#  ", "###", "#  ", "#  "}},
    {'G', {"###", "#  ", "# #", "# #", "###"}},
    {'H', {"# #", "# #", "###", "# #", "# #"}},
    {'I', {"###", " # ", " # ", " # ", "###"}},
    {'K', {"# #", "# #", "## ", "# #", "# #"}},
    {'L', {"#  ", "#  ", "#  ", "#  ", "###"}},
    {'M', {"#   #", "## ##", "# # #", "#   #", "#   #"}},
    {'N', {"#  #", "## #", "# ##", "#  #", "#  #"}},
    {'O', {"###", "# #", "# #", "# #", "###"}},
    {'P', {"###", "# #", "###", "#  ", "#  "}},
    {'Q', {"###", "# #", "# #", "###", "  #"}},
    {'R', {"## ", "# #", "## ", "# #", "# #"}},
    {'S', {" ##", "#  ", " # ", "  #", "## "}},
    {'T', {"###", " # ", " # ", " # ", " # "}},
    {'U', {"# #", "# #", "# #", "# #", "###"}},
    {'V', {"# #", "# #", "# #", "# #", " # "}},
    {'W', {"#   #", "#   #", "# # #", "## ##", "#   #"}},
    {'X', {"# #", "# #", " # ", "# #", "# #"}},
    {'Y', {"# #", "# #", " # ", " # ", " # "}},
};
const int glyph_count = static_cast<int>(sizeof(glyphs) / sizeof(glyphs[0]));
const int glyph_height = 5;

// 表から字を探す。ない字（空白など）は nullptr
// Find a character in the table. Characters that are not there (such as a space) give nullptr.
const Glyph* find_glyph(char character) {
    for (int k = 0; k < glyph_count; k++) {
        if (glyphs[k].character == character) {
            return &glyphs[k];
        }
    }
    return nullptr;
}

// text を書いたときの幅（ピクセル）
// The width of text in pixels.
int text_width(const char* text) {
    int width = 0;
    for (const char* p = text; *p != '\0'; p++) {
        const Glyph* found = find_glyph(*p);
        width += (found == nullptr) ? 4 : static_cast<int>(std::strlen(found->rows[0])) + 1;
    }
    return width;
}

// text を、左上が (x, y) の位置から書く。字と字のあいだは 1 ドット空ける。表にない字（空白など）は、3 ドット分の空白にする
// Draw text starting at (x, y). Leave one pixel between characters. Characters not in the table, such as spaces, use three pixels of space.
void draw_text(Canvas& canvas, const char* text, int x, int y, Color color) {
    int cursor = x;
    for (const char* p = text; *p != '\0'; p++) {
        const Glyph* found = find_glyph(*p);
        if (found == nullptr) {
            cursor += 4;
            continue;
        }
        const int glyph_width = static_cast<int>(std::strlen(found->rows[0]));
        for (int row = 0; row < glyph_height; row++) {
            for (int column = 0; column < glyph_width; column++) {
                if (found->rows[row][column] == '#') {
                    set_pixel(canvas, cursor + column, y + row, color);
                }
            }
        }
        cursor += glyph_width + 1;
    }
}

// (x0, y0) から幅 w、高さ h の四角を color で塗る。数字の後ろを暗くするための道具
// Fill a rectangle of width w and height h from (x0, y0) with color. Used to darken the area behind the numbers.
void fill_rect(Canvas& canvas, int x0, int y0, int w, int h, Color color) {
    for (int y = y0; y < y0 + h; y++) {
        for (int x = x0; x < x0 + w; x++) {
            set_pixel(canvas, x, y, color);
        }
    }
}

// 画面の左上に、行を並べて書く。後ろを暗くして、絵の上でも読めるようにする。最初の行は黄色
// Write lines at the top left of the screen. Darken the area behind them so they can be read over the image. The first line is yellow.
const int max_hud_lines = 8;
struct Hud {
    char lines[max_hud_lines][40] = {};
    Color colors[max_hud_lines] = {};
    int count = 0;
};

void add_line(Hud& hud, Color color, const char* text) {
    if (hud.count >= max_hud_lines) {
        return;
    }
    std::snprintf(hud.lines[hud.count], sizeof(hud.lines[hud.count]), "%s", text);
    hud.colors[hud.count] = color;
    hud.count++;
}

void draw_hud(Canvas& canvas, const Hud& hud) {
    const int line_height = glyph_height + 2;
    int width = 0;
    for (int k = 0; k < hud.count; k++) {
        width = std::max(width, text_width(hud.lines[k]));
    }
    fill_rect(canvas, 0, 0, width + 3, hud.count * line_height + 2, from_hex(0x000000));
    for (int k = 0; k < hud.count; k++) {
        draw_text(canvas, hud.lines[k], 2, 2 + k * line_height, hud.colors[k]);
    }
}

// 場面 2 の四角形の、角の番号を、角の少し外側に書く
// Write the corner numbers of the scene 2 quad a little outside each corner.
void draw_corner_numbers(Canvas& canvas, const World& world, const Settings& settings, const Mat4& projection) {
    Mat4 model = identity();
    Mat4 view_projection = identity();
    scene_matrices(settings, projection, model, view_projection);
    std::vector<Vec3> world_positions;
    std::vector<Vec3> screen;
    place_vertices(canvas, world.quad.positions, model, view_projection, world_positions, screen);

    Vec2 center = {0.0f, 0.0f};
    for (const Vec3& s : screen) {
        center.x += s.x * 0.25f;
        center.y += s.y * 0.25f;
    }
    const char* names[4] = {"0", "1", "2", "3"};
    for (int k = 0; k < 4; k++) {
        // 真ん中から角へ向かう向きに、8 ピクセル外へ出した位置
        // A position 8 pixels further out, in the direction from the middle to the corner.
        const float dx = screen[k].x - center.x;
        const float dy = screen[k].y - center.y;
        const float distance = std::max(std::sqrt(dx * dx + dy * dy), 1.0f);
        const int x = static_cast<int>(std::floor(screen[k].x + dx / distance * 8.0f)) - 1;
        const int y = static_cast<int>(std::floor(screen[k].y + dy / distance * 8.0f)) - 2;
        fill_rect(canvas, x - 1, y - 1, 5, 7, from_hex(0x000000));
        draw_text(canvas, names[k], x, y, from_hex(0xFFFFFF));
    }
}

// 今の状態を、画面の下の小さな四角の印で示す。選ばれているものだけ明るい
// 左から順に、1、2、3（場面）、Q（四角形のまま）、X（対角線 1–3）、L（分けて読む）、E（ふちの線）、F（違いを光らせる）、回っている
// Show the current state with small squares at the bottom of the screen. Only the selected ones are bright.
// From left to right: 1, 2, 3 (scenes), Q (as a quad), X (diagonal 1-3), L (split when loading), E (edges), F (light up differences), and turning.
void draw_marks(Canvas& canvas, const Settings& settings) {
    const Color lit = from_hex(0xF0F0F0);
    const Color dim = from_hex(0x40405A);
    const bool states[9] = {settings.scene == 1, settings.scene == 2, settings.scene == 3, !settings.split, settings.diagonal == 1, settings.split_on_load, settings.show_edges, settings.show_difference, settings.rotating};
    const int y = canvas.height - 6;
    for (int k = 0; k < 9; k++) {
        fill_rect(canvas, 2 + k * 10, y, 8, 4, states[k] ? lit : dim);
    }
}

// 場面 3 の地面で、4 つの角が同じ平面にない四角形を数える。距離が 0.001 より大きいものを「同じ平面にない」とする
// Count the quads of the scene 3 ground whose 4 corners are not on one plane. A distance larger than 0.001 counts as "not on one plane".
void count_not_flat(const QuadMesh& mesh, int& not_flat, float& max_distance) {
    not_flat = 0;
    max_distance = 0.0f;
    const int quad_count = static_cast<int>(mesh.corners.size() / 4);
    for (int q = 0; q < quad_count; q++) {
        const Vec3 a = mesh.positions[mesh.corners[q * 4]];
        const Vec3 b = mesh.positions[mesh.corners[q * 4 + 1]];
        const Vec3 c = mesh.positions[mesh.corners[q * 4 + 2]];
        const Vec3 d = mesh.positions[mesh.corners[q * 4 + 3]];
        const float distance = std::abs(plane_distance(a, b, c, d));
        if (distance > 0.001f) {
            not_flat++;
        }
        max_distance = std::max(max_distance, distance);
    }
}

// 場面 2 の四角形の、画面の上での形
// The shape of the scene 2 quad on the screen.
int quad_shape(const Canvas& canvas, const World& world, const Settings& settings, const Mat4& projection) {
    Mat4 model = identity();
    Mat4 view_projection = identity();
    scene_matrices(settings, projection, model, view_projection);
    std::vector<Vec3> world_positions;
    std::vector<Vec3> screen;
    place_vertices(canvas, world.quad.positions, model, view_projection, world_positions, screen);
    return classify_shape(to_vec2(screen[0]), to_vec2(screen[1]), to_vec2(screen[2]), to_vec2(screen[3]));
}

// 場面 2 の四角形の、真ん中の高さ。分けた対角線の、両端の高さの平均（三角形は平らなので、対角線の真ん中の高さが、四角形の真ん中の高さになる）
// The height at the middle of the scene 2 quad: the average height of the two ends of the diagonal used for splitting (the triangles are flat, so the middle of the diagonal is the middle of the quad).
float middle_height(const QuadMesh& quad, int diagonal) {
    return (quad.positions[diagonal].y + quad.positions[diagonal + 2].y) * 0.5f;
}

// 2 枚の絵を比べる。kind が 0 なら色が違うピクセル、1 なら other だけが塗っていて current が塗っていないピクセルを数える
// marked には current の絵を入れ、数えたピクセルを color にする
// Compare 2 images. When kind is 0, count pixels whose colors differ. When kind is 1, count pixels that other drew but current did not.
// Put the current image in marked, and set the counted pixels to color.
int compare_images(const std::vector<Color>& current, const std::vector<float>& current_depth, const std::vector<Color>& other, const std::vector<float>& other_depth, int kind, Color color, std::vector<Color>& marked) {
    marked = current;
    int count = 0;
    for (size_t i = 0; i < current.size(); i++) {
        bool hit = false;
        if (kind == 0) {
            hit = current[i].r != other[i].r || current[i].g != other[i].g || current[i].b != other[i].b;
        } else {
            hit = other_depth[i] < 1.0f && current_depth[i] >= 1.0f;
        }
        if (hit) {
            marked[i] = color;
            count++;
        }
    }
    return count;
}

// M：場面 2 の四角形を、持ち上げる量を 6 通り変えて、それぞれ 360 度（1 度ずつ）回し、数えた表をコンソールに出す
// 表の数は、どれも 360 個の向きの合計か、数えた向きの数
// M: for the scene 2 quad, try 6 lift amounts, turn it through 360 degrees (1 degree at a time) for each, and print a table of the counts to the console.
// Each number in the table is a total over the 360 directions, or a number of directions.
void measure_quad(Canvas& canvas, std::vector<float>& depth_buffer, const World& world, Settings settings, const Mat4& projection) {
    const float lifts[6] = {0.0f, 0.5f, 1.0f, 1.5f, 2.0f, 2.5f};
    settings.scene = 2;
    std::printf("measuring the quad of scene 2: 6 lift amounts x 360 directions (1 degree apart)\n");
    std::printf("  convex / concave / crossed: the number of directions with each shape on the screen\n");
    std::printf("  same: directions where the quad (4 edges) fills exactly the same pixels as 2 triangles split along 0-2\n");
    std::printf("  missed: directions where the quad (4 edges) misses pixels that 2 triangles (0-2) fill. missed px: their total, and the largest in one direction\n");
    std::printf("  empty: directions where the quad (4 edges) fills nothing, but 2 triangles fill something\n");
    std::printf("  0-2 vs 1-3: directions where the 2 diagonals give different pictures (any pixel color), and the average number of such pixels\n");
    std::printf("  tested px and edge tests: per direction, filling as a quad / as 2 triangles (0-2)\n");
    std::printf("%5s %7s %7s %7s %5s %7s %10s %7s %6s %10s %9s %18s %18s\n", "lift", "convex", "concave", "crossed", "same", "missed", "missed px", "max", "empty", "0-2vs1-3", "avg px", "tested px", "edge tests");

    World w = world;
    std::vector<Color> quad_pixels;
    std::vector<float> quad_depth;
    std::vector<Color> tri0_pixels;
    std::vector<float> tri0_depth;
    std::vector<Color> marked;
    for (float lift : lifts) {
        settings.lift = lift;
        w.quad = make_quad(lift);
        int shapes[3] = {};
        int same = 0;
        int missed_directions = 0;
        long long missed_pixels = 0;
        int missed_max = 0;
        int empty = 0;
        int diagonal_differs = 0;
        long long diagonal_pixels = 0;
        long long quad_tested = 0;
        long long quad_edges = 0;
        long long tri_tested = 0;
        long long tri_edges = 0;
        for (int degree = 0; degree < 360; degree++) {
            settings.angle = to_radians(static_cast<float>(degree));
            shapes[quad_shape(canvas, w, settings, projection)]++;

            Stats quad_stats;
            render(canvas, depth_buffer, w, settings, projection, false, 0, quad_stats);
            quad_pixels = canvas.pixels;
            quad_depth = depth_buffer;

            Stats tri0_stats;
            render(canvas, depth_buffer, w, settings, projection, true, 0, tri0_stats);
            tri0_pixels = canvas.pixels;
            tri0_depth = depth_buffer;

            Stats tri1_stats;
            render(canvas, depth_buffer, w, settings, projection, true, 1, tri1_stats);

            const int missed = compare_images(quad_pixels, quad_depth, tri0_pixels, tri0_depth, 1, Color{}, marked);
            const int extra = compare_images(tri0_pixels, tri0_depth, quad_pixels, quad_depth, 1, Color{}, marked);
            if (missed == 0 && extra == 0) {
                same++;
            }
            if (missed > 0) {
                missed_directions++;
                missed_pixels += missed;
                missed_max = std::max(missed_max, missed);
            }
            if (quad_stats.painted_pixels == 0 && tri0_stats.painted_pixels > 0) {
                empty++;
            }
            const int differs = compare_images(tri0_pixels, tri0_depth, canvas.pixels, depth_buffer, 0, Color{}, marked);
            if (differs > 0) {
                diagonal_differs++;
                diagonal_pixels += differs;
            }
            quad_tested += quad_stats.tested_pixels;
            quad_edges += quad_stats.edge_tests;
            tri_tested += tri0_stats.tested_pixels;
            tri_edges += tri0_stats.edge_tests;
        }
        const double average_differs = diagonal_differs > 0 ? static_cast<double>(diagonal_pixels) / diagonal_differs : 0.0;
        char tested[32];
        char edges[32];
        std::snprintf(tested, sizeof(tested), "%lld / %lld", quad_tested / 360, tri_tested / 360);
        std::snprintf(edges, sizeof(edges), "%lld / %lld", quad_edges / 360, tri_edges / 360);
        std::printf("%5.2f %7d %7d %7d %5d %7d %10lld %7d %6d %10d %9.1f %18s %18s\n", static_cast<double>(lift), shapes[0], shapes[1], shapes[2], same, missed_directions, missed_pixels, missed_max, empty, diagonal_differs, average_differs, tested, edges);
    }
}

// キーが押された瞬間だけ true を返す。押しっぱなしでは1回しか反応しない
// Return true only on the frame when the key is pressed. Holding it down does not trigger it again.
bool key_pressed(Canvas& canvas, int key, bool was_down[]) {
    const bool is_down = canvas.is_key_down(key);
    const bool pressed = is_down && !was_down[key];
    was_down[key] = is_down;
    return pressed;
}

// 今の場面の数字を、コンソールに出す
// Print the numbers of the current scene to the console.
void print_report(const Canvas& canvas, const World& world, const Settings& settings, const Mat4& projection, const Stats& stats, int compared) {
    const double degrees = static_cast<double>(settings.angle) * 180.0 / static_cast<double>(std::numbers::pi_v<float>);
    std::printf("scene %d, turned %.1f degrees\n", settings.scene, std::fmod(degrees, 360.0));
    if (settings.scene == 1) {
        std::printf("  %s\n", settings.split_on_load ? (settings.diagonal == 0 ? "faces split into triangles (diagonal 0-2)" : "faces split into triangles (diagonal 1-3)") : "only triangle faces, quads skipped (the same as #09)");
        std::printf("  faces (f lines) %d, skipped lines %d, triangles %d, triangles drawn (facing the camera) %d\n", world.model_counts.face_lines, world.model_counts.skipped_lines, static_cast<int>(world.model[settings.diagonal].indices.size() / 3), stats.triangles);
        std::printf("  painted pixels %d. pixels that change with the other diagonal: %d\n", stats.painted_pixels, compared);
    } else if (settings.scene == 2) {
        const QuadMesh& quad = world.quad;
        std::printf("  %s\n", settings.split ? (settings.diagonal == 0 ? "2 triangles, split along diagonal 0-2" : "2 triangles, split along diagonal 1-3") : "one quad, filled with 4 edge functions");
        std::printf("  lift %.2f, distance of corner 3 from the plane of corners 0, 1, 2: %.3f, shape on screen: %s\n", static_cast<double>(settings.lift), static_cast<double>(plane_distance(quad.positions[0], quad.positions[1], quad.positions[2], quad.positions[3])), shape_name(quad_shape(canvas, world, settings, projection)));
        std::printf("  height at the middle: %.3f with diagonal 0-2, %.3f with diagonal 1-3\n", static_cast<double>(middle_height(quad, 0)), static_cast<double>(middle_height(quad, 1)));
        std::printf("  quads filled %d, triangles filled %d, painted pixels %d, tested pixels %lld, edge function evaluations %lld\n", stats.quads, stats.triangles, stats.painted_pixels, stats.tested_pixels, stats.edge_tests);
        if (settings.split) {
            std::printf("  pixels that change with the other diagonal: %d\n", compared);
        } else {
            std::printf("  pixels that 2 triangles (diagonal %s) fill, but the quad missed: %d\n", settings.diagonal == 0 ? "0-2" : "1-3", compared);
        }
    } else {
        int not_flat = 0;
        float max_distance = 0.0f;
        count_not_flat(world.terrain, not_flat, max_distance);
        std::printf("  2 triangles per quad, split along diagonal %s\n", settings.diagonal == 0 ? "0-2" : "1-3");
        std::printf("  quads %d, not flat %d, largest distance of corner 3 from the plane of corners 0, 1, 2: %.3f\n", static_cast<int>(world.terrain.corners.size() / 4), not_flat, static_cast<double>(max_distance));
        std::printf("  triangles drawn (facing the camera) %d, painted pixels %d, pixels that change with the other diagonal: %d\n", stats.triangles, stats.painted_pixels, compared);
    }
}

int main() {
    Canvas canvas(320, 180, 4);  // 320×180 の絵を、4倍に拡大して表示する / Display a 320x180 image enlarged 4 times.

    // 透視投影の行列。縦の視野角は 50 度。ニアは 0.1、ファーは 100（#07 から使っている値）
    // Perspective projection matrix. The vertical field of view is 50 degrees. Near is 0.1 and far is 100 (the values used since #07).
    const float aspect = static_cast<float>(canvas.width) / static_cast<float>(canvas.height);
    const Mat4 projection = perspective(to_radians(50.0f), aspect, 0.1f, 100.0f);

    // 描くものを作る。モデルは、プロジェクトのフォルダの house.obj を読む
    // Build everything to draw. The model is read from house.obj in the project folder.
    Settings settings;
    World world;
    world.quad = make_quad(settings.lift);
    world.terrain = make_terrain();
    load_model(world, settings);

    // 回す速さ（1 秒あたりのラジアン）と、持ち上げる速さ（1 秒あたり）、持ち上げられる限り
    // Turning speed (radians per second), lifting speed (per second), and the highest lift.
    const float turn_speed = 0.5f;
    const float key_turn_speed = 1.0f;
    const float lift_speed = 0.75f;
    const float max_lift = 2.5f;

    std::vector<float> depth_buffer(canvas.width * canvas.height, 1.0f);
    bool was_down[256] = {};
    bool report = true;

    std::printf("1: model (house.obj)   2: one quad   3: bumpy ground   Esc: quit\n");
    std::printf("Q: fill the quad as a quad (4 edge functions) or as 2 triangles (scene 2)   X: diagonal 0-2 or 1-3   W S (hold): lift or lower corner 3 (scene 2)\n");
    std::printf("L: skip quad faces (same as #09) or split them when loading (scene 1)   E: draw edges   F: light up differences\n");
    std::printf("Space: pause or resume turning   Left Right: turn   I: print the numbers   M: measure the quad of scene 2 and print a table   R: back to the start\n");

    while (canvas.update()) {
        if (canvas.is_key_down(key_escape)) {
            break;
        }
        const float dt = std::min(canvas.delta_time, 0.1f);

        // 切り替え。押された瞬間だけ反応する
        // Switches react only when a key is first pressed.
        const bool is_1 = key_pressed(canvas, '1', was_down);
        const bool is_2 = key_pressed(canvas, '2', was_down);
        const bool is_3 = key_pressed(canvas, '3', was_down);
        const bool is_q = key_pressed(canvas, 'Q', was_down);
        const bool is_x = key_pressed(canvas, 'X', was_down);
        const bool is_l = key_pressed(canvas, 'L', was_down);
        const bool is_e = key_pressed(canvas, 'E', was_down);
        const bool is_f = key_pressed(canvas, 'F', was_down);
        const bool is_i = key_pressed(canvas, 'I', was_down);
        const bool is_m = key_pressed(canvas, 'M', was_down);
        const bool is_r = key_pressed(canvas, 'R', was_down);
        const bool is_space = key_pressed(canvas, key_space, was_down);
        if (is_1 || is_2 || is_3) {
            settings.scene = is_1 ? 1 : (is_2 ? 2 : 3);
            report = true;
        }
        if (is_q) {
            settings.split = !settings.split;
            report = true;
        }
        if (is_x) {
            settings.diagonal = 1 - settings.diagonal;
            report = true;
        }
        if (is_l) {
            settings.split_on_load = !settings.split_on_load;
            load_model(world, settings);
            report = true;
        }
        if (is_e) {
            settings.show_edges = !settings.show_edges;
        }
        if (is_f) {
            settings.show_difference = !settings.show_difference;
            report = true;
        }
        if (is_space) {
            settings.rotating = !settings.rotating;
        }
        if (is_i) {
            report = true;
        }
        if (is_r) {
            const int scene = settings.scene;
            const bool reload = settings.split_on_load;
            settings = Settings{};
            settings.scene = scene;
            world.quad = make_quad(settings.lift);
            if (reload) {
                load_model(world, settings);
            }
            report = true;
        }

        // 回す。Space で止めていても、矢印キーでは回せる
        // Turn. The arrow keys turn it even while Space has paused the turning.
        if (settings.rotating) {
            settings.angle += turn_speed * dt;
        }
        if (canvas.is_key_down(key_right)) {
            settings.angle += key_turn_speed * dt;
        }
        if (canvas.is_key_down(key_left)) {
            settings.angle -= key_turn_speed * dt;
        }

        // 場面 2 の 3 番の角を、持ち上げる・下げる。変わったら、四角形を作り直す
        // Lift or lower corner 3 in scene 2. When it changes, rebuild the quad.
        if (settings.scene == 2) {
            float lift = settings.lift;
            if (canvas.is_key_down('W')) {
                lift += lift_speed * dt;
            }
            if (canvas.is_key_down('S')) {
                lift -= lift_speed * dt;
            }
            lift = std::clamp(lift, 0.0f, max_lift);
            if (lift != settings.lift) {
                settings.lift = lift;
                world.quad = make_quad(lift);
            }
        }

        if (is_m) {
            measure_quad(canvas, depth_buffer, world, settings, projection);
        }

        // 今の設定で描く
        // Draw with the current settings.
        Stats stats;
        render(canvas, depth_buffer, world, settings, projection, settings.split, settings.diagonal, stats);

        // 比べる絵を描いて、数える。場面 2 で四角形のまま塗るときは、三角形 2 つの絵と比べて、塗れなかったピクセルを数える（いつも数えて、MISS に出す）
        // それ以外で、F のときや、数字を出すときは、対角線をもう一方にした絵と比べて、色が違うピクセルを数える
        // Draw an image to compare with, and count. When scene 2 is filled as a quad, compare with the 2-triangle image and count the pixels it missed (always counted, and shown as MISS).
        // Otherwise, with F or when printing numbers, compare with the image using the other diagonal and count the pixels whose color differs.
        const bool as_quad = settings.scene == 2 && !settings.split;
        int compared = 0;
        if (as_quad || settings.show_difference || report) {
            const std::vector<Color> current = canvas.pixels;
            const std::vector<float> current_depth = depth_buffer;
            Stats other_stats;
            std::vector<Color> marked;
            if (as_quad) {
                render(canvas, depth_buffer, world, settings, projection, true, settings.diagonal, other_stats);
                compared = compare_images(current, current_depth, canvas.pixels, depth_buffer, 1, from_hex(0xFF2020), marked);
            } else {
                const bool split = settings.scene == 2 ? settings.split : true;
                render(canvas, depth_buffer, world, settings, projection, split, 1 - settings.diagonal, other_stats);
                compared = compare_images(current, current_depth, canvas.pixels, depth_buffer, 0, from_hex(0xFFE000), marked);
            }
            canvas.pixels = settings.show_difference ? marked : current;
            depth_buffer = current_depth;
        }

        if (settings.show_edges) {
            draw_edges(canvas, world, settings, projection);
        }
        if (settings.scene == 2) {
            draw_corner_numbers(canvas, world, settings, projection);
        }

        // 画面の左上の数字
        // Numbers at the top left of the screen.
        const Color yellow = from_hex(0xFFE000);
        const Color white = from_hex(0xF0F0F0);
        const char* diagonal_name = settings.diagonal == 0 ? "0-2" : "1-3";
        char text[40];
        Hud hud;
        if (settings.scene == 1) {
            if (settings.split_on_load) {
                std::snprintf(text, sizeof(text), "SPLIT %s", diagonal_name);
                add_line(hud, yellow, text);
            } else {
                add_line(hud, yellow, "SKIP QUADS");
            }
            std::snprintf(text, sizeof(text), "FACES %d", world.model_counts.face_lines);
            add_line(hud, white, text);
            std::snprintf(text, sizeof(text), "SKIPPED %d", world.model_counts.skipped_lines);
            add_line(hud, white, text);
            std::snprintf(text, sizeof(text), "TRI %d", static_cast<int>(world.model[settings.diagonal].indices.size() / 3));
            add_line(hud, white, text);
        } else if (settings.scene == 2) {
            const QuadMesh& quad = world.quad;
            if (settings.split) {
                std::snprintf(text, sizeof(text), "TRIANGLES %s", diagonal_name);
                add_line(hud, yellow, text);
            } else {
                add_line(hud, yellow, "QUAD 4 EDGES");
            }
            std::snprintf(text, sizeof(text), "LIFT %.2f", static_cast<double>(settings.lift));
            add_line(hud, white, text);
            std::snprintf(text, sizeof(text), "OFF %.2f", static_cast<double>(std::abs(plane_distance(quad.positions[0], quad.positions[1], quad.positions[2], quad.positions[3]))));
            add_line(hud, white, text);
            std::snprintf(text, sizeof(text), "SHAPE %s", shape_name(quad_shape(canvas, world, settings, projection)));
            add_line(hud, white, text);
            if (settings.split) {
                std::snprintf(text, sizeof(text), "MID %.2f", static_cast<double>(middle_height(quad, settings.diagonal)));
            } else {
                std::snprintf(text, sizeof(text), "MID ?");
            }
            add_line(hud, white, text);
        } else {
            int not_flat = 0;
            float max_distance = 0.0f;
            count_not_flat(world.terrain, not_flat, max_distance);
            std::snprintf(text, sizeof(text), "TRIANGLES %s", diagonal_name);
            add_line(hud, yellow, text);
            std::snprintf(text, sizeof(text), "QUADS %d", static_cast<int>(world.terrain.corners.size() / 4));
            add_line(hud, white, text);
            std::snprintf(text, sizeof(text), "NOT FLAT %d", not_flat);
            add_line(hud, white, text);
            std::snprintf(text, sizeof(text), "OFF MAX %.2f", static_cast<double>(max_distance));
            add_line(hud, white, text);
        }
        std::snprintf(text, sizeof(text), "PIX %d", stats.painted_pixels);
        add_line(hud, white, text);
        if (as_quad) {
            std::snprintf(text, sizeof(text), "MISS %d", compared);
            add_line(hud, from_hex(0xFF6060), text);
        } else if (settings.show_difference) {
            std::snprintf(text, sizeof(text), "DIF %d", compared);
            add_line(hud, yellow, text);
        }
        draw_hud(canvas, hud);
        draw_marks(canvas, settings);

        if (report) {
            print_report(canvas, world, settings, projection, stats, compared);
            report = false;
        }

        canvas.present();
    }
}
