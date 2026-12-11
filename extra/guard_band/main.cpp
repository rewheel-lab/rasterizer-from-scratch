// 番外編「ガードバンド」の実験用プログラム
// ラスタライザー編 #12 の完成形（部屋を歩く。床と壁はタイル、ニアクリッピングの clip_near）を土台にして、画面からはみ出す三角形の扱いを比べる
// #12 のコードは、ニアの面でだけ三角形を切る。画面の左右と上下は切らずに、fill_triangle で調べる範囲を画面の中に切り詰めて、はみ出した部分を塗るときに捨てている（のりしろモード）
// 実験用に、視錐台の6つの面（ニア・ファー・左右・上下）すべてで切るモードを足した（全部切るモード）。実験だけのコードで、本編には入れない
// 2つのモードで、切った三角形の数、切ってできた三角形の数、塗ったピクセルの数、1フレームの時間を数えて比べる。部屋は #12 と同じ。1 = 1m
//
// 操作
//   W A S D … 歩く。マウスの左ボタンのドラッグか、矢印キーで見回す（#12 と同じ）
//   1     … 全部切るモード（6つの面すべてで切る。3つの頂点が全部同じ面の外にある三角形は、切る前に丸ごと捨てる）
//   2     … のりしろモード（ニアの面だけで切る。#12 のまま。丸ごと外にある三角形も、捨てずに切る）。最初はこちら
//   X     … 丸ごと外にある三角形を、切る前に捨てるかの入り切り。今のモードのまま、捨てるかどうかだけ変わる
//   V     … 引きの視点の入り切り。画面の枠（四角）の外まで、三角形を線で見せる
//   C     … 押している間、切ってできた三角形に色をつける（オレンジと水色が交互）
//   T     … 決まった道を、最初から自動で歩くかの入り切り。同じ道を何度でも歩けるので、数を比べやすい
//   F     … もう一方のモードの絵と、色が違うピクセルを光らせるかの入り切り
//   M     … 決まった道を一定の間隔で歩きながら、4つの設定で数えて、結果の表をコンソールに出す
//   I     … 今のフレームの数字を、コンソールに出す
//   R     … 最初の位置に戻る
//   Space … 自動で歩いているとき、止める、動かす
//   Esc   … 終わる
// 切り替えたときは、今のモードと、そのフレームの数字をコンソールに出す
// 画面の左上の数字は、1フレームで数えたもの。字は高さ 5 ピクセルの自作の文字
//   上の行 … 今のモード。ALL は全部切る、NEAR はニアだけ。OUT が付いたら、丸ごと外の三角形を切る前に捨てている
//   CUT    … 切った三角形（面を横切っていて、切り口に新しい頂点ができたもの）
//   NEW    … 切ってできた三角形（切った三角形が、切ったあとに何枚になったかの合計）
//   OUT    … 3つの頂点が全部、同じ面の外にある三角形（丸ごと見えない）
//   PIX    … 塗ったピクセル
//   MS     … 絵を作る部分の時間（ミリ秒。最近のフレームの平均）
//   DIF    … F のとき、もう一方のモードの絵と色が違うピクセル
// 画面の下の小さな四角の印は、今の状態（明るいのが選ばれている）。左から順に、1、2、X、V、C、T、F、M
// 引きの視点の線の色：白は画面の枠。灰色は枠の中の三角形、オレンジは枠をはみ出している三角形、水色は切ってできた三角形、暗い青は枠の外にある三角形
// Experimental program for the extra episode "Guard Band." / Compare how triangles extending beyond the screen are handled, using the completed Rasterizer #12 room scene with tiled floor and walls and near clipping via clip_near. / #12 clips triangles only at the near plane. It does not clip screen edges; fill_triangle clamps its test bounds to the screen and discards out-of-screen pixels while filling (the guard-band mode). / Add an experimental mode that clips against all six frustum planes (near, far, left, right, top, bottom; the clip-all mode). This code is experimental and is not part of the main episodes. / Compare both modes by counting clipped triangles, triangles produced, filled pixels, and frame time. The room matches #12; 1 unit = 1 meter. / / Controls / W A S D: walk. Drag the left mouse button or use arrow keys to look around, as in #12. / 1: clip-all mode (clip against all six planes; discard a triangle before clipping if all three vertices are outside the same plane). / 2: guard-band mode (clip only at the near plane, as in #12; even wholly outside triangles are clipped). This is the default. / X: toggle rejecting wholly outside triangles before clipping; keeps the current mode and changes only rejection. / V: toggle the pulled-back view, which draws triangle outlines outside the screen rectangle. / C: while held, color triangles created by clipping, alternating orange and cyan. / T: toggle automatic walking along a fixed path from the beginning; repeatable paths make counts comparable. / F: toggle highlighting pixels whose color differs from the other mode's image. / M: walk the fixed path at regular intervals, count with four settings, and print a result table to the console. / I: print current-frame numbers. / R: return to the starting position. / Space: pause/resume automatic walking. / Esc: exit. / On a mode switch, print the mode and that frame's numbers. / Top-left numbers show per-frame counts, drawn with custom 5-pixel-high text. / First row: current mode. ALL means clip all planes; NEAR means near plane only. OUT means wholly outside triangles are rejected before clipping. / CUT: triangles crossing a plane and gaining a new vertex at the cut. / NEW: total triangles produced by clipping. / OUT: triangles with all three vertices outside the same plane (wholly invisible). / PIX: filled pixels. / MS: time spent drawing, in milliseconds (recent frame average). / DIF: with F enabled, pixels whose colors differ from the other mode. / Small squares at the bottom show active settings (the selected one is bright), left to right: 1, 2, X, V, C, T, F, M. / Pulled-back view line colors: white is the screen rectangle; gray is a triangle inside it; orange extends beyond it; cyan was created by clipping; dark blue is outside the rectangle.

#include <algorithm>
#include <chrono>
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
    // カメラの近くを正しく扱う方法は、#12 の clip_near（三角形をニアの面で切る）
    // NaN は、どんな数と比べても false になる。だから「範囲の中」を調べて ! を付ける形にすると、NaN もここで捨てられる
    // Skip lines that contain points far outside the screen.
    // When z is almost 0, dividing by it produces a very large number. Drawing the line as is can take hundreds of millions of steps and freeze the program. If the value is too large for int, it can break.
    // We will handle points near the camera correctly with clip_near in #12 (which clips triangles against the near plane).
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

// 貼るための画像（テクスチャ）。1マスを、画面のピクセルと区別して「テクセル」と呼ぶ
// texels は、上の行から順に、左から右へ並ぶ。(x, y) は texels[y * width + x]。y が 0 の行が、画像の一番上
// An image to apply as a texture. Call each cell a texel to distinguish it from a screen pixel.
// Store texels row by row, from left to right. (x, y) is texels[y * width + x]. Row y = 0 is the top row of the image.
struct Texture {
    int width = 0;
    int height = 0;
    std::vector<Color> texels;
};

// バイト列の offset 番目から、2バイトの整数を読む
// BMP の数は、小さい桁のバイトから先に並んでいる（リトルエンディアン）。だから、後ろのバイトほど大きい桁にずらして足す
// Read a 2-byte integer starting at offset in the byte array.
// BMP stores the least significant byte first (little-endian). Shift the later bytes by more bits before adding them.
int read_int16(const std::vector<uint8_t>& bytes, size_t offset) {
    return bytes[offset] | (bytes[offset + 1] << 8);
}

// バイト列の offset 番目から、4バイトの整数を読む。高さのマイナスも、そのまま読める
// Read a 4-byte integer starting at offset in the byte array. This also reads negative heights correctly.
int read_int32(const std::vector<uint8_t>& bytes, size_t offset) {
    return bytes[offset] | (bytes[offset + 1] << 8) | (bytes[offset + 2] << 16) | (bytes[offset + 3] << 24);
}

// BMP ファイルを読んで、texture に入れる。読めたら true
// 読めるのは、24 ビット（1ピクセルが3バイト）で、圧縮していないものだけ。ペイントの「24 ビット ビットマップ」で保存したものがこれ
// BMP は、先頭のヘッダー（幅・高さなど）のあとに、色の数字がずらっと並んでいるだけ。並び方の決まりが3つある
//   1. 色は、青・緑・赤の順に並んでいる（Color は赤・緑・青の順）
//   2. 1行の長さは、4バイトの倍数になるように、行の終わりに詰め物が入っている
//   3. 行は、画像の一番下の行から順に並んでいる
// 読めないものは、理由を出して false を返す
// Read a BMP file into texture. Return true if it was read successfully.
// Only read uncompressed 24-bit files (3 bytes per pixel). This is what Paint saves as a 24-bit Bitmap.
// After its header (such as width and height), a BMP file is just a sequence of color values. They follow three rules:
// 1. Colors are stored blue, green, red (Color stores red, green, blue).
// 2. Each row is padded at the end so its length is a multiple of 4 bytes.
// 3. Rows are stored from the bottom of the image to the top.
// If the file cannot be read, print the reason and return false.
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

    // 先頭の2文字は "BM"。ヘッダーは、ファイルヘッダー（14バイト）と、画像の情報（40バイト以上）
    // The first two characters are "BM". The headers are the 14-byte file header and the 40-byte-or-larger information header.
    if (file_size < 54 || bytes[0] != 'B' || bytes[1] != 'M') {
        std::printf("not a BMP file: %s\n", path);
        return false;
    }

    const int pixel_offset = read_int32(bytes, 10);  // 色の数字が始まる位置 / The start of the color data.
    // 画像の情報（情報ヘッダー）の長さ。40 以上なら、幅や高さの場所が同じ
    // The size of the information header. If it is 40 or larger, the width and height are at the same offsets.
    const int header_size = read_int32(bytes, 14);  
    const int width = read_int32(bytes, 18);
    const int height = read_int32(bytes, 22);
    // 1ピクセルのビット数。24 ビットなら、青・緑・赤で3バイト
    // Bits per pixel. A 24-bit pixel uses 3 bytes: blue, green, and red.
    const int bits = read_int16(bytes, 28);  
    const int compression = read_int32(bytes, 30);  // 0 が圧縮なし / 0 means no compression.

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
        // 高さがマイナスの BMP は、上の行から並んでいる。読み方が変わるので、ここでは読まない
        // Do not read BMP files with a negative height. They store rows from the top, which needs a different reading method.
        std::printf("unsupported BMP: rows are stored from the top (negative height): %s\n", path);
        return false;
    }

    // 大きすぎる画像や、壊れたヘッダーの数を、そのまま信じない。巨大な表を作ろうとして、プログラムが止まるため
    // Do not trust sizes from an oversized image or broken header. Trying to create an enormous buffer would stop the program.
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
            // 詰め物は、行の頭へ飛ぶ line_start の計算で、自然に読み飛ばされる
            // The line_start calculation, which jumps to the start of a row, skips the padding automatically.
            const int i = line_start + x * 3;
            // ファイルの中は、青、緑、赤の順
            // Store file colors in blue, green, red order.
            texture.texels[y * width + x] = Color{bytes[i + 2], bytes[i + 1], bytes[i]};  
        }
    }

    std::printf("loaded: %s (%d x %d)\n", path, width, height);
    return true;
}

// 1色だけの 1×1 の画像を作る。UV を持たないモデル（ティーポット）に貼ると、どこを取っても同じ色になる
// そうすると、UV のあるものも、ないものも、同じ描き方で描ける
// Make a 1x1 image with one color. When applied to a model without UVs (the teapot), every sample has the same color.
// This lets us draw models with and without UVs in the same way.
Texture make_solid_texture(Color color) {
    Texture texture;
    texture.width = 1;
    texture.height = 1;
    texture.texels.push_back(color);
    return texture;
}

// 画像から、UV の位置の色を1つ取る。UV は、左上が (0, 0)、右下が (1, 1)。画像が何マスでも、同じ数字で位置を言える
// 最近傍：UV が入っているテクセルの色を、そのまま返す。まわりのテクセルとは混ぜない
// Sample one color from the image at a UV position. UV runs from (0, 0) at the top left to (1, 1) at the bottom right, so the same values work for images of any size.
// Nearest-neighbor filtering returns the color of the texel that contains the UV. Do not blend it with nearby texels.
Color sample_nearest(const Texture& texture, float u, float v) {
    // 繰り返し（ラップ）：整数の部分を捨てて、小数部分だけを使う。1 を超えても、マイナスでも 0〜1 に収まり、同じ模様が並ぶ
    // Wrap by discarding the integer part and keeping only the fraction. The result stays from 0 to 1, even for values above 1 or below 0, so the pattern repeats.
    const float wrapped_u = u - std::floor(u);
    const float wrapped_v = v - std::floor(v);

    // 0〜1 に画像の幅（高さ）を掛けると、テクセルの番号になる
    // 誤差で、ちょうど 1 になることがある。そのままだと画像の外の番号なので、一番端に切り詰める
    // Multiply the range 0 to 1 by the image width or height to get a texel index.
    // Rounding errors can make the value exactly 1, which is outside the image. Clamp it to the last texel.
    const int x = std::clamp(static_cast<int>(wrapped_u * static_cast<float>(texture.width)), 0, texture.width - 1);
    const int y = std::clamp(static_cast<int>(wrapped_v * static_cast<float>(texture.height)), 0, texture.height - 1);
    return texture.texels[y * texture.width + x];
}

// 画面の上に置いた頂点。w で割ったあとの位置と、UV を混ぜるのに要る 1 / w、UV を持つ
// A vertex on screen. It stores the position after dividing by w, plus 1 / w and UV for interpolating UVs.
struct ScreenVertex {
    // x, y は画面のピクセルの位置。z は w で割ったあとの深度（0 が手前、1 が奥）
    // x and y are screen pixel positions. z is depth after dividing by w (0 is near, 1 is far).
    Vec3 position;  
    // 1 / w。w は、割る前の4つ目の値で、カメラからの奥行きと同じ
    // The value after dividing by w. Before division, w is the fourth component and is the same as camera depth.
    float inv_w;  
    Vec2 uv;  // x が u、y が v / x is u, and y is v.
};

// 四角形（x, y から幅 w、高さ h）を color で塗る。印や文字の後ろを描くための道具
// Fill a rectangle from (x, y) with width w and height h in color, used behind markers and text.
void fill_rect(Canvas& canvas, int x, int y, int w, int h, Color color) {
    for (int v = 0; v < h; v++) {
        for (int u = 0; u < w; u++) {
            set_pixel(canvas, x + u, y + v, color);
        }
    }
}

// 視錐台（カメラから見える範囲）を囲む面の数。ニア・ファー・右・左・上・下の6つ
// Number of planes enclosing the view frustum: near, far, right, left, top, and bottom.
const int plane_count = 6;

// 1フレームで、何をどれだけしたかの記録。数えるだけで、絵には影響しない
// Record of per-frame work. Counting does not affect the image.
struct Stats {
    int triangles;  // 描こうとした三角形（切る前の数） / Triangles submitted for drawing, before clipping.
    int inside;  // 6つの面のどれからも、はみ出していない三角形（切らずに描ける） / Triangles inside all six planes and drawable without clipping.
    // 3つの頂点が全部、同じ面の外にある三角形（丸ごと見えない）
    // Triangles with all three vertices outside the same plane (wholly invisible).
    int outside;  
    // 切った三角形（面を横切っていて、切り口に新しい頂点ができたもの）
    // Triangles clipped by a plane, creating a new vertex where they cross it.
    int cut;  
    int new_triangles;  // 切ってできた三角形（切った三角形が、切ったあとに何枚になったかの合計） / Total triangles produced by clipping.
    // 切ってみたら、何も残らなかった三角形（3つの頂点が別々の面の外にあって、同じ面の外ではなかったもの）
    // Triangles that became empty after clipping: vertices were outside different planes, but not all outside the same one.
    int vanished;  
    int cut_by_plane[plane_count];  // 面ごとに、その面で切った三角形 / Triangles clipped against this plane.
    // 塗る関数に渡した三角形（切ったあとの数。裏向きは除く）
    // Triangles passed to the fill function after clipping, excluding back-facing ones.
    int drawn;  
    // バウンディングボックスの中で、三角形の中かを調べたピクセル
    // Pixels tested for triangle coverage inside the bounding box.
    long long tested_pixels;  
    long long covered_pixels;  // 三角形の中だったピクセル / Pixels found inside a triangle.
    long long shaded_pixels;  // 深度テストにも勝って、色を塗ったピクセル / Pixels that passed the depth test and were colored.
};

// a, b, c を頂点とする三角形の中を、画像で塗る
// 頂点は、画面の上の位置（ピクセル）と深度、1 / w、UV を持つ
// 頂点は、画面の上で時計回りに並べる。反時計回りだと面積がマイナスになり、何も塗られない
// 塗る色は、UV の位置の画像の色に、面の明るさ light（0〜1）を掛けたもの
// depth_buffer は、ピクセルごとに、今までに塗ったものの中で一番手前の深度を覚えておく表。canvas.pixels と同じ並びで、(x, y) は depth_buffer[y * canvas.width + x]
// stats には、調べたピクセル、三角形の中だったピクセル、塗ったピクセルの数を足していく
// Fill triangle abc with a texture. / Vertices contain screen pixel position, depth, 1/w, and UV. / Vertices are clockwise on screen; counterclockwise gives negative area and fills nothing. / Multiply the texture color at the interpolated UV by face brightness light (0–1). / depth_buffer stores the nearest depth drawn at each pixel, laid out like canvas.pixels; (x, y) maps to depth_buffer[y * canvas.width + x]. / Add tested, inside, and filled pixel counts to stats.
void fill_triangle(Canvas& canvas, std::vector<float>& depth_buffer, const ScreenVertex& a, const ScreenVertex& b, const ScreenVertex& c, const Texture& texture, float light, Stats& stats) {
    // 辺の判定は、画面の上の位置（x, y）だけで行う
    // Test edges using only the screen position (x, y).
    const Vec2 a_xy = to_vec2(a.position);
    const Vec2 b_xy = to_vec2(b.position);
    const Vec2 c_xy = to_vec2(c.position);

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
    const float box_min_x = std::clamp(std::min(a_xy.x, std::min(b_xy.x, c_xy.x)), 0.0f, last_x);
    const float box_max_x = std::clamp(std::max(a_xy.x, std::max(b_xy.x, c_xy.x)), 0.0f, last_x);
    const float box_min_y = std::clamp(std::min(a_xy.y, std::min(b_xy.y, c_xy.y)), 0.0f, last_y);
    const float box_max_y = std::clamp(std::max(a_xy.y, std::max(b_xy.y, c_xy.y)), 0.0f, last_y);

    // 小数の範囲を、外へ広げて整数にする。ぎりぎり内側のピクセルを取りこぼさないため
    // Round the fractional range outward to integers so we do not miss pixels at the edge.
    const int min_x = static_cast<int>(std::floor(box_min_x));
    const int max_x = static_cast<int>(std::ceil(box_max_x));
    const int min_y = static_cast<int>(std::floor(box_min_y));
    const int max_y = static_cast<int>(std::ceil(box_max_y));

    // 調べるピクセルの数。画面の外にはみ出した三角形も、切り詰めた四角形の分だけは調べることになる
    // Number of pixels tested. Even triangles extending off-screen are tested across their clamped bounding rectangle.
    stats.tested_pixels += static_cast<long long>(max_x - min_x + 1) * static_cast<long long>(max_y - min_y + 1);

    // 3本の辺が、上の辺か左の辺か。三角形ごとに1回決めれば足りる
    // Whether each of the three edges is a top or left edge. Decide once per triangle.
    const bool top_left0 = is_top_left(b_xy, c_xy);
    const bool top_left1 = is_top_left(c_xy, a_xy);
    const bool top_left2 = is_top_left(a_xy, b_xy);

    // 頂点ごとに、UV を w で割っておく（1 / w を掛ける）。これも、三角形ごとに1回決めれば足りる
    // Divide each vertex's UV by w (multiply by 1 / w). Do this once per vertex, not once per triangle.
    const Vec2 a_uv_over_w = Vec2{a.uv.x * a.inv_w, a.uv.y * a.inv_w};
    const Vec2 b_uv_over_w = Vec2{b.uv.x * b.inv_w, b.uv.y * b.inv_w};
    const Vec2 c_uv_over_w = Vec2{c.uv.x * c.inv_w, c.uv.y * c.inv_w};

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
                stats.covered_pixels++;

                // 重心座標。辺の値を面積で割ると、合計がちょうど 1 になる3つの数になる
                // b0 は a の割合。a に近いほど、a の向かい側の辺 b → c が作る三角形が大きくなるため
                // Barycentric coordinates: three values whose sum is 1 when edge values are divided by area. / b0 is the weight for a; the closer the point is to a, the larger the opposite triangle formed by edge b → c.
                const float b0 = e0 / area;
                const float b1 = e1 / area;
                const float b2 = e2 / area;

                // 深度も、同じ割合で混ぜる。w で割ったあとの深度は、画面の上でまっすぐ（一次式で）変わるので、そのまま混ぜてよい
                // Blend depth with the same weights. Depth after dividing by w changes linearly on screen, so it can be blended directly.
                const float depth = b0 * a.position.z + b1 * b.position.z + b2 * c.position.z;

                // 今までに塗ったものより手前のときだけ、色を塗って、記録も書き換える（深度テスト）
                // 色は、手前だと決まったピクセルだけ求める。奥に隠れるピクセルの分は、無駄になるため
                // Only draw the color and update the depth record if this pixel is closer than what has been drawn so far (depth test).
                // Calculate the color only for pixels that are in front. Calculating it for hidden pixels would be wasted work.
                const int index = y * canvas.width + x;
                if (depth < depth_buffer[index]) {
                    depth_buffer[index] = depth;
                    stats.shaded_pixels++;

                    // UV も、同じ割合で混ぜたい。でも、そのまま混ぜると、斜めの面で歪む
                    // 画面の上でまっすぐ（一次式で）変わるのは、w で割った値。だから、u / w、v / w、1 / w を混ぜて、最後に w で割り戻す（透視補正）
                    // We want to interpolate UVs with the same weights too, but interpolating them directly distorts slanted surfaces.
                    // Values divided by w change linearly on screen. So interpolate u / w, v / w, and 1 / w, then divide them back by 1 / w (perspective-correct interpolation).
                    const float inv_w = b0 * a.inv_w + b1 * b.inv_w + b2 * c.inv_w;
                    const float u_over_w = b0 * a_uv_over_w.x + b1 * b_uv_over_w.x + b2 * c_uv_over_w.x;
                    const float v_over_w = b0 * a_uv_over_w.y + b1 * b_uv_over_w.y + b2 * c_uv_over_w.y;

                    // 割り戻す。割り算は遅いので、w を1回だけ求めて、u と v には掛け算で戻す
                    // Recover the original values. Division is slow, so calculate w once and multiply u and v by it.
                    const float w = 1.0f / inv_w;
                    const float u = u_over_w * w;
                    const float v = v_over_w * w;

                    // 画像から色を取って、面の明るさを掛ける
                    // Sample a color from the image and multiply it by the face brightness.
                    set_pixel(canvas, x, y, scale_color(sample_nearest(texture, u, v), light));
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

// カメラ。位置と向きで決まる。向きは、左右の向き（ヨー）と上下の向き（ピッチ）の2つの角度（ラジアン）
// ヨーは、0 で +Z（奥）を向き、増やすと右へ回る。ピッチは、0 で水平を向き、増やすと下を向く（#11 の camera_tilt と同じ向き）
// Camera. Its position and orientation define the view. Orientation uses two angles in radians: yaw (left and right) and pitch (up and down).
// At yaw 0, the camera faces +Z (away); increasing yaw turns right. At pitch 0, it faces level; increasing pitch looks down (same direction as camera_tilt in #11).
struct Camera {
    Vec3 position;
    float yaw;
    float pitch;
};

// ビュー行列。世界の位置を、カメラから見た位置に直す。カメラは原点にいて、+Z（奥）を向いた形になる
// カメラを右に動かすのは、世界を左に動かすのと同じ。だから、カメラの動きの逆を、世界に掛ける
// 右の行列から順に効く。まず位置を戻し（カメラを原点へ）、次にヨーを戻し、最後にピッチを戻す
// カメラは、ヨーで水平に回ってから、ピッチで上下に傾く。戻すときは、その逆の順番になる
// View matrix. Convert world positions to positions seen from the camera. The camera becomes the origin and faces +Z (away).
// Moving the camera right is the same as moving the world left, so apply the inverse of the camera's motion to the world.
// Matrices take effect from the right. First undo the position (move the camera to the origin), then undo yaw, then undo pitch.
// The camera turns horizontally with yaw, then tilts up or down with pitch. To undo this, use the reverse order.
Mat4 make_view(const Camera& camera) {
    const Vec3 p = camera.position;
    return rotate_x(-camera.pitch) * rotate_y(-camera.yaw) * translate(-p.x, -p.y, -p.z);
}

// 頂点。透視投影まで掛け終わった位置（w で割る前）と、UV を持つ
// w で割る前の形で持つのは、割ると、w が消えてしまうため。UV の透視補正に、割る前の w が要る
// A vertex. It stores the position after perspective projection (before dividing by w) and its UV.
// Keep the position before dividing because division removes w. We need the original w for perspective-correct UV interpolation.
struct Vertex {
    Vec4 position;
    Vec2 uv;  // x が u、y が v / x is u, and y is v.
};

// w で割ってから、画面のピクセルの位置と深度にする。vertex の位置は、透視投影まで掛け終わった点
// 返す頂点の position は、x, y が画面のピクセルの位置で、z が w で割ったあとの深度（ニアで 0、ファーで 1）
// カメラの後ろ（w が 0 以下）の点は、ここでは正しく扱えない。割ると、x と y の符号が反転して、画面の反対側のずっと遠くへ飛ぶ
// だから、ここへ渡す前に、clip_near で、ニアより後ろを切り落としておく
// Divide by w to get the screen pixel position and depth. vertex.position is the point after projection.
// In the returned vertex, position.x and position.y are screen pixel coordinates, and position.z is depth after dividing by w (0 at the near plane and 1 at the far plane).
// Points behind the camera (w <= 0) are not handled correctly here. After division, x and y change sign and the point flies far off to the opposite side of the screen.
// So use clip_near before calling this to remove points behind the near plane.
ScreenVertex to_screen(const Canvas& canvas, const Vertex& vertex) {
    const Vec4 clip = vertex.position;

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

    // 割る前の w は、UV を混ぜるときに要る。1 / w にして、頂点に持たせておく
    // We need w before division to interpolate UVs. Store its reciprocal (1 / w) in the vertex.
    return ScreenVertex{Vec3{sx, sy, depth}, 1.0f / clip.w, vertex.uv};
}

// 頂点が、ニアの面より後ろ（カメラの側）にあるか。ニアの面は、カメラの少し前に置いた、見えない面
// 透視投影を掛けたあとの z は、ニアの面の上で 0、ファーで 1 になる。だから、z が 0 より小さければ、ニアの面よりカメラの側にある
// Check whether a vertex is behind the near plane (on the camera side). The near plane is an invisible plane just in front of the camera.
// After projection, z is 0 on the near plane and 1 on the far plane. So if z is less than 0, the vertex is on the camera side of the near plane.
bool is_behind(const Vertex& vertex) {
    return vertex.position.z < 0.0f;
}

// 2つの頂点の間を、割合 t（0 で a、1 で b）で混ぜる。位置も UV も、同じ割合で混ぜる
// w で割る前の位置と UV は、辺の上を、同じ割合で変わっていく。だから、同じ t で混ぜれば、辺の上の1点になる
// Interpolate between two vertices with amount t (0 at a, 1 at b). Interpolate both position and UV with the same amount.
// Before dividing by w, position and UV both change linearly along the edge. So using the same t gives a point on that edge.
Vertex lerp(const Vertex& a, const Vertex& b, float t) {
    return Vertex{
        Vec4{
            a.position.x + (b.position.x - a.position.x) * t,
            a.position.y + (b.position.y - a.position.y) * t,
            a.position.z + (b.position.z - a.position.z) * t,
            a.position.w + (b.position.w - a.position.w) * t,
        },
        Vec2{
            a.uv.x + (b.uv.x - a.uv.x) * t,
            a.uv.y + (b.uv.y - a.uv.y) * t,
        },
    };
}

// 辺 a → b が、ニアの面を横切る点を返す。a は前（ニアの面の上か、その向こう側）、b は後ろ
// z は、a で 0 以上、b でマイナス。a から b へ進むと、z は a.z から b.z へ変わる。0 になるのは、全体（a.z - b.z）のうち、a.z だけ進んだところ
// 呼ぶときは、いつも前の頂点を a にする。隣の三角形と共有する辺を、どちらの三角形でも同じ式で切ると、切った点がぴったり同じになって、すき間が開かない
// Return where edge a -> b crosses the near plane. a is in front (on or beyond the near plane), and b is behind it.
// z is at least 0 at a and negative at b. As we move from a to b, z changes from a.z to b.z. It reaches 0 after moving a.z out of the total distance (a.z - b.z).
// Always pass the front vertex as a. Cutting a shared edge with the same formula in both triangles gives exactly the same point, with no gap.
Vertex cut_edge(const Vertex& a, const Vertex& b) {
    const float t = a.position.z / (a.position.z - b.position.z);
    return lerp(a, b, t);
}

// 三角形 a, b, c を、ニアの面で切る。残った三角形を、頂点3つずつ out の後ろに足していく（足すのは 0 個、1 個、2 個のどれか）
// 切ったあとの三角形も、頂点の並びは、元と同じ時計回りのまま
// 後ろにある頂点の数で、場合を分ける。0 個、1 個、2 個、3 個の4通りしかない
// Clip triangle a, b, c against the near plane. Add each remaining triangle to the end of out, three vertices at a time (we add 0, 1, or 2 triangles).
// The clipped triangles keep the original clockwise vertex order.
// There are four cases, based on how many vertices are behind the plane: 0, 1, 2, or 3.
void clip_near(const Vertex& a, const Vertex& b, const Vertex& c, std::vector<Vertex>& out) {
    const Vertex v[3] = {a, b, c};
    const bool behind[3] = {is_behind(a), is_behind(b), is_behind(c)};
    const int behind_count = (behind[0] ? 1 : 0) + (behind[1] ? 1 : 0) + (behind[2] ? 1 : 0);

    // 0 個：全部前にある。切らずに、そのまま残す
    // 0 behind: all vertices are in front. Keep the triangle as it is.
    if (behind_count == 0) {
        out.push_back(a);
        out.push_back(b);
        out.push_back(c);
        return;
    }

    // 3 個：全部後ろにある。何も残らない
    // 3 behind: all vertices are behind. Nothing remains.
    if (behind_count == 3) {
        return;
    }

    // 1 個か 2 個：三角形の辺が、ニアの面を横切る。3つのうち、1つだけ前後が違う頂点（仲間はずれ）を p とする
    // 後ろが1個なら、その後ろの頂点が p。後ろが2個なら、1つだけの前の頂点が p。三角形の並びの順で、p の次を q、その次を r と呼ぶ
    // (a, b, c) を (b, c, a) と回して数えても、同じ三角形のまま。時計回りも変わらない
    // 1 or 2 behind: triangle edges cross the near plane. Let p be the one vertex on the other side from the other two.
    // If one vertex is behind, that vertex is p. If two are behind, the only front vertex is p. In triangle order, call the next vertex q and the one after it r.
    // Rotating (a, b, c) to (b, c, a) keeps the same triangle and its clockwise winding.
    const bool p_is_behind = (behind_count == 1);
    int p_index = 0;
    for (int i = 0; i < 3; i++) {
        if (behind[i] == p_is_behind) {
            p_index = i;
        }
    }
    const Vertex& p = v[p_index];
    const Vertex& q = v[(p_index + 1) % 3];
    const Vertex& r = v[(p_index + 2) % 3];

    if (behind_count == 2) {
        // 2 個：p だけが前にある。辺 p → q と p → r が横切る点と、p で、小さな三角形が1つ残る
        // 2 behind: only p is in front. The two edge intersections on p -> q and p -> r, together with p, leave one small triangle.
        const Vertex pq = cut_edge(p, q);
        const Vertex pr = cut_edge(p, r);
        out.push_back(p);
        out.push_back(pq);
        out.push_back(pr);
    } else {
        // 1 個：p だけが後ろにある。角が1つ切り落とされて、残るのは、q, r と、辺が横切る点2つの、四角形
        // 辺 p → q と、辺 r → p が横切る点を求める。前の頂点（q、r）を、a にして渡す
        // 1 behind: only p is behind. Clipping removes one corner and leaves a quadrilateral made from q, r, and two edge intersections.
        // Find the intersections on p -> q and r -> p. Pass the front vertices (q and r) as a.
        const Vertex pq = cut_edge(q, p);
        const Vertex rp = cut_edge(r, p);

        // 四角形は、1つの三角形では塗れない。対角線 q → rp で、三角形2つに分ける
        // One triangle cannot fill a quadrilateral. Split it into two triangles along diagonal q -> rp.
        out.push_back(q);
        out.push_back(r);
        out.push_back(rp);
        out.push_back(q);
        out.push_back(rp);
        out.push_back(pq);
    }
}

// ここから先は、全部切るモード（実験用）のコード。#12 の clip_near は、ニアの1つの面だけを切った。それを、6つの面に広げる
// 視錐台の6つの面は、w で割る前の座標で表すと、内側が「距離 >= 0」になる式になる
// w で割ると、画面に映る範囲は、x と y が -1〜1、z が 0〜1（ニアが 0）。割る前は、それぞれに w を掛けた範囲になる
//   0 ニア … 0 <= z       1 ファー … z <= w
//   2 右   … x <= w       3 左     … -w <= x
//   4 上   … y <= w       5 下     … -w <= y
// The following code is for the experimental clip-all mode. #12's clip_near clips against only the near plane; extend it to all six planes. / Before dividing by w, each frustum plane is expressed as a distance >= 0 for points inside. / After division, the visible range is x and y from -1 to 1, and z from 0 to 1 (near is 0). Before division, multiply each bound by w: / 0 near: 0 <= z; 1 far: z <= w / 2 right: x <= w; 3 left: -w <= x / 4 top: y <= w; 5 bottom: -w <= y.
const char* const plane_names[plane_count] = {"near", "far", "right", "left", "top", "bottom"};

// 頂点から、面までの距離の目安。0 以上なら面の内側、マイナスなら外側
// 本当の距離ではない（面の向きを表す、長さ1の数で割っていない）。内側か外側かを調べるのと、切る位置の割合 t を求めるのには、これで足りる
// Signed distance measure from a vertex to a plane. Nonnegative is inside; negative is outside. / It is not true distance because it is not divided by the plane normal's unit length. It is enough to classify points and calculate clipping parameter t.
float plane_distance(const Vertex& vertex, int plane) {
    const Vec4 p = vertex.position;
    switch (plane) {
        case 0:
            return p.z;
        case 1:
            return p.w - p.z;
        case 2:
            return p.w - p.x;
        case 3:
            return p.w + p.x;
        case 4:
            return p.w - p.y;
        default:
            return p.w + p.y;
    }
}

// 頂点が、6つの面のどれの外にあるかを、ビットで返す。面 k の外にあれば、k 番目のビットが 1
// 0 なら、どの面の外でもない（視錐台の中）。3つの頂点の値を & して 0 でなければ、3つとも同じ面の外にある
// Return a bitmask of the planes a vertex lies outside. Bit k is 1 when outside plane k. / Zero means inside the frustum. If bitwise AND of all three vertex masks is nonzero, all are outside the same plane.
int outside_code(const Vertex& vertex) {
    int code = 0;
    for (int plane = 0; plane < plane_count; plane++) {
        if (plane_distance(vertex, plane) < 0.0f) {
            code |= 1 << plane;
        }
    }
    return code;
}

// 切ったあとの頂点が、最大でいくつになるか。三角形の3個から始めて、面で切るたびに、最大1個ずつ増える。面は6つなので、3 + 6 = 9 個
// Maximum number of vertices after clipping. Start with 3; each of 6 plane clips can add at most one, so 3 + 6 = 9.
const int max_polygon_vertices = 9;

// 多角形。頂点は、画面の上で時計回りの順に並べる
// Polygon with vertices ordered clockwise on screen.
struct Polygon {
    Vertex vertices[max_polygon_vertices];
    int count;
};

// 多角形 in を、1つの面で切って、内側に残る部分を out に入れる。面を横切って、新しい頂点を作ったときは true を返す
// 辺（1つ前の頂点 → 今の頂点）ごとに、場合を分ける。#12 の clip_near と同じ考え方
//   内側 → 内側：今の頂点を残す
//   内側 → 外側：面を横切る点を残す
//   外側 → 内側：面を横切る点と、今の頂点を残す
//   外側 → 外側：何も残らない
// 面を横切る点は、いつも内側の頂点から外側の頂点へ向けて求める（cut_edge と同じ理由。隣の三角形と共有する辺で、切った点がぴったり同じになる）
// 頂点の並びの順番は変わらないので、切ったあとも時計回りのまま
// Clip polygon in against one plane and write the inside portion to out. Return true if an edge crossed the plane and created a vertex. / Handle each edge from the previous vertex to the current one, as in #12 clip_near. / Inside to inside: keep current vertex. / Inside to outside: keep the intersection. / Outside to inside: keep the intersection and current vertex. / Outside to outside: keep nothing. / Always calculate the intersection from the inside vertex toward the outside vertex, as in cut_edge, so adjacent triangles sharing an edge get exactly the same clipped point. / Vertex order stays unchanged, so the result remains clockwise.
bool clip_polygon(const Polygon& in, int plane, Polygon& out) {
    out.count = 0;
    bool has_cut = false;
    for (int i = 0; i < in.count; i++) {
        const Vertex& current = in.vertices[i];
        const Vertex& previous = in.vertices[(i + in.count - 1) % in.count];
        const float current_distance = plane_distance(current, plane);
        const float previous_distance = plane_distance(previous, plane);
        const bool is_current_inside = current_distance >= 0.0f;
        const bool is_previous_inside = previous_distance >= 0.0f;

        // 配列の外に書かないための見張り。切る位置の計算の誤差で、面すれすれの頂点が内側と外側を行き来すると、頂点が余計に増えることがある
        // Guard against writing past the array. Rounding in the clipping calculation can make a vertex near the plane flip between inside and outside, creating extra vertices.
        if (out.count + 2 > max_polygon_vertices) {
            break;
        }

        if (is_current_inside != is_previous_inside) {
            // 面を横切る点。内側の頂点の距離は 0 以上、外側はマイナス。だから、割り算の分母は 0 にならない
            // Intersection with the plane. Inside vertex distance is nonnegative and outside distance is negative, so the division denominator cannot be zero.
            const Vertex& inside = is_current_inside ? current : previous;
            const Vertex& outside = is_current_inside ? previous : current;
            const float inside_distance = is_current_inside ? current_distance : previous_distance;
            const float outside_distance = is_current_inside ? previous_distance : current_distance;
            const float t = inside_distance / (inside_distance - outside_distance);
            out.vertices[out.count] = lerp(inside, outside, t);
            out.count++;
            has_cut = true;
        }
        if (is_current_inside) {
            out.vertices[out.count] = current;
            out.count++;
        }
    }
    return has_cut;
}

// 三角形 a, b, c を、ファー・右・左・上・下の5つの面で切る（ニアは、先に clip_near で切っておく）
// 残った三角形を、頂点3つずつ out の後ろに足す
// 面を1つずつ、多角形を切っていく。最後に残った多角形は、1つの頂点から扇のように、三角形に分ける（頂点の並びは時計回りのまま）
// cut_planes には、面ごとに「その面で切ったか」を記録する。切ったときだけ true にして、false には戻さない
// Clip triangle abc against the far, right, left, top, and bottom planes; clip near first with clip_near. / Append each resulting triangle to out as three vertices. / Clip the polygon against each plane in turn. Triangulate the final polygon as a fan from its first vertex; the order remains clockwise. / cut_planes records whether each plane clipped the triangle. Set it true when clipping occurs and never reset it to false.
void clip_rest(const Vertex& a, const Vertex& b, const Vertex& c, std::vector<Vertex>& out, bool cut_planes[]) {
    Polygon current = {{a, b, c}, 3};
    Polygon next = {};
    for (int plane = 1; plane < plane_count; plane++) {
        if (clip_polygon(current, plane, next)) {
            cut_planes[plane] = true;
        }
        current = next;
        if (current.count < 3) {
            return;
        }
    }
    for (int i = 1; i + 1 < current.count; i++) {
        out.push_back(current.vertices[0]);
        out.push_back(current.vertices[i]);
        out.push_back(current.vertices[i + 1]);
    }
}

// 三角形の集まり。頂点の位置の並びと、三角形の番号の並びを、別々に持つ
// 1つの頂点を、いくつもの三角形が使い回すため。同じ頂点の位置を、何度も書かずに済む
// A mesh is a collection of vertices and triangles. Store the vertex positions and triangle indices separately.
// Many triangles reuse the same vertex, so we do not have to write the same position again and again.
struct Mesh {
    std::vector<Vec3> positions;  // 頂点の位置 / Vertex position.
    // 頂点ごとの UV。positions と同じ数。OBJ から読んだモデルは UV を持たないので、空のまま
    // UV coordinates for each vertex, with the same count as positions. Models loaded from OBJ have no UVs, so this stays empty.
    std::vector<Vec2> uvs;  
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

// 寝かせた床。y = 0 の平らな面で、真ん中が原点。横は x が -half_width〜half_width、奥行きは z が -half_depth〜half_depth
// cells_x × cells_z 個のタイルに分けて作る。1つのタイルは四角形で、三角形2つ。(1, 1) なら、大きな四角形1つ
// 分けても、床の形も模様も変わらない。#12 では、カメラが床の上に立つ。大きな三角形1つだと、カメラの前から後ろまでまたがってしまう
// タイルに分けておくと、カメラの後ろに頂点があるのは、カメラのすぐ近くのタイルだけになる
// 位置も UV も、角から角へ、まっすぐ（一次式で）変える。UV は、右へ 0〜repeat_u、奥へ 0〜repeat_v。1 を超えると、画像が繰り返される
// A flat floor at y = 0 with its center at the origin. It spans x = -half_width to half_width and z = -half_depth to half_depth.
// Build it as cells_x x cells_z tiles. Each tile is a quad made of two triangles. With (1, 1), the floor is one large quad.
// Dividing it into tiles does not change its shape or texture. In #12 the camera stands on the floor. One large triangle would stretch from in front of the camera to behind it.
// With tiles, only the ones near the camera have vertices behind it.
// Position and UV both change linearly from corner to corner. UV ranges from 0 to repeat_u to the right and 0 to repeat_v into the distance. Values above 1 repeat the image.
Mesh make_floor(float half_width, float half_depth, float repeat_u, float repeat_v, int cells_x, int cells_z) {
    Mesh mesh;

    // 頂点は、(cells_x + 1) × (cells_z + 1) 個の格子。i が右へ、j が奥へ数える
    // Vertices form a grid with (cells_x + 1) x (cells_z + 1) points. i counts to the right, and j counts into the distance.
    for (int j = 0; j <= cells_z; j++) {
        for (int i = 0; i <= cells_x; i++) {
            // 左が 0、右が 1
            // 0 on the left, 1 on the right.
            const float s = static_cast<float>(i) / static_cast<float>(cells_x);  
            const float t = static_cast<float>(j) / static_cast<float>(cells_z);  // 手前が 0、奥が 1 / 0 in front, 1 in back.
            mesh.positions.push_back(Vec3{-half_width + 2.0f * half_width * s, 0.0f, -half_depth + 2.0f * half_depth * t});
            mesh.uvs.push_back(Vec2{repeat_u * s, repeat_v * t});
        }
    }

    // 1つのタイルを、対角線で三角形2つに分ける。頂点は、上から見て時計回りに並べる（表が上を向く）
    // Split each tile into two triangles along a diagonal. Order vertices clockwise when viewed from above, so the front faces up.
    for (int j = 0; j < cells_z; j++) {
        for (int i = 0; i < cells_x; i++) {
            const int front_left = j * (cells_x + 1) + i;
            const int back_left = front_left + (cells_x + 1);
            const int back_right = back_left + 1;
            const int front_right = front_left + 1;
            mesh.indices.push_back(front_left);
            mesh.indices.push_back(back_left);
            mesh.indices.push_back(back_right);
            mesh.indices.push_back(front_left);
            mesh.indices.push_back(back_right);
            mesh.indices.push_back(front_right);
        }
    }
    return mesh;
}

// 立てた板。底の真ん中が原点で、カメラのほう（手前、-Z）を向く
// 床と同じように、cells_x × cells_y 個のタイルに分けて作る。(1, 1) なら、大きな四角形1つ（三角形2つ）
// UV は、画像の左上が板の左上、右下が板の右下になるように割り当てる。右へ 0〜repeat_u、下へ 0〜repeat_v
// 1 を超えると、画像が繰り返される。壁のように大きな板に、小さな画像を並べて貼るときに使う
// Triangulate each tile along a diagonal. Order the vertices clockwise when viewed from above so the front faces up.
Mesh make_board(float half_width, float height, float repeat_u, float repeat_v, int cells_x, int cells_y) {
    Mesh mesh;

    // 頂点は、(cells_x + 1) × (cells_y + 1) 個の格子。i が右へ、j が上へ数える
    // Vertices form a grid with (cells_x + 1) x (cells_y + 1) points. i counts to the right, and j counts upward.
    for (int j = 0; j <= cells_y; j++) {
        for (int i = 0; i <= cells_x; i++) {
            // 左が 0、右が 1
            // 0 on the left, 1 on the right.
            const float s = static_cast<float>(i) / static_cast<float>(cells_x);  
            // 下が 0、上が 1
            // Bottom is 0, top is 1.
            const float t = static_cast<float>(j) / static_cast<float>(cells_y);  
            mesh.positions.push_back(Vec3{-half_width + 2.0f * half_width * s, height * t, 0.0f});
            mesh.uvs.push_back(Vec2{repeat_u * s, repeat_v * (1.0f - t)});  // 画像は上の行が v = 0 / The top row of the image is v = 0.
        }
    }

    // 1つのタイルを、対角線で三角形2つに分ける。頂点は、手前から見て時計回りに並べる
    // Split each tile into two triangles along a diagonal. Order the vertices clockwise when viewed from the front.
    for (int j = 0; j < cells_y; j++) {
        for (int i = 0; i < cells_x; i++) {
            const int bottom_left = j * (cells_x + 1) + i;
            const int top_left = bottom_left + (cells_x + 1);
            const int top_right = top_left + 1;
            const int bottom_right = bottom_left + 1;
            mesh.indices.push_back(bottom_left);
            mesh.indices.push_back(top_left);
            mesh.indices.push_back(top_right);
            mesh.indices.push_back(bottom_left);
            mesh.indices.push_back(top_right);
            mesh.indices.push_back(bottom_right);
        }
    }
    return mesh;
}

// 三角形 a, b, c の法線。面に垂直で、長さが1の向き
// 三角形の2本の辺（a から b と、a から c）の外積を取る。画面の上で時計回りに並んだ三角形（表）では、この順番で取ると、外へ向く
// 長さを1にしておくのは、あとの内積を「向きのそろい具合」にするため
// Normal for triangle a, b, c. It is a unit direction perpendicular to the surface.
// Take the cross product of its two edges (from a to b and from a to c). For a clockwise triangle on screen (front-facing), this order points outward.
// Make its length 1 so later dot products show how closely directions align.
Vec3 face_normal(Vec3 a, Vec3 b, Vec3 c) {
    return normalize(cross(b - a, c - a));
}

// 切り方の設定。キーで切り替える
// Clipping settings, toggled with keys.
struct Settings {
    // true なら、6つの面すべてで切る（全部切るモード）。false なら、ニアの面だけで切る（のりしろモード。#12 のまま）
    // If true, clip against all six planes (clip-all mode). If false, clip only against near (guard-band mode, as in #12).
    bool clip_all;  
    // true なら、3つの頂点が全部同じ面の外にある三角形を、切る前に捨てる
    // If true, discard triangles whose three vertices are outside the same plane before clipping.
    bool reject_outside;  
    // false なら、切って画面の位置にするところまでで止めて、塗らない。切る仕事と塗る仕事の時間を、分けて測るため
    // If false, stop after clipping and converting to screen coordinates without filling; this separates clipping time from drawing time.
    bool paint;  
};

// 引きの視点の縮め具合。画面の枠（四角）が、canvas の真ん中に、この倍率で縮んで入る
// 0.4 なら、枠の外は、左右に 240 ピクセル、上下に 135 ピクセルぶんまで見える（枠の幅 320 ピクセルのとき）
// Scale of the pulled-back view. The screen rectangle is drawn at this scale in the center of canvas. / At 0.4, with a 320-pixel-wide rectangle, the view extends 240 pixels beyond it horizontally and 135 vertically.
const float wide_scale = 0.4f;

// 画面の上の位置（ピクセル。枠の中は 0〜width、0〜height）を、引きの視点の canvas の位置に直す
// Convert screen pixel coordinates (0 to width and 0 to height inside the rectangle) to positions in the pulled-back canvas view.
Vec2 to_wide(const Canvas& canvas, Vec2 p) {
    const float center_x = static_cast<float>(canvas.width) * 0.5f;
    const float center_y = static_cast<float>(canvas.height) * 0.5f;
    return Vec2{center_x + (p.x - center_x) * wide_scale, center_y + (p.y - center_y) * wide_scale};
}

// 線 a → b を、canvas の四角の中に収まる部分だけに切り詰める。収まる部分がなければ false を返す
// 画面から遠く離れた点を持つ線（ニアの近くで、画面の何十倍にもなる辺）を、そのまま引くと、何万歩も進んで遅い。先に切り詰めておく
// t は 0（a）から 1（b）まで。四角の4つの辺それぞれについて、線が内側にいる t の範囲を求め、全部に共通する範囲だけ残す
// Clip line a → b to the portion inside the canvas rectangle; return false if there is none. / A line with a point far from the screen (near the near plane, an edge can span many screen widths) would take thousands of steps to draw. Clip it first. / t runs from 0 at a to 1 at b. For each rectangle edge, find the t interval inside it and keep only the interval common to all four.
bool clip_line_to_canvas(const Canvas& canvas, Vec2& a, Vec2& b) {
    const float dx = b.x - a.x;
    const float dy = b.y - a.y;
    const float last_x = static_cast<float>(canvas.width - 1);
    const float last_y = static_cast<float>(canvas.height - 1);

    // 内側にいる条件は、どの辺も「p * t <= q」の形になる。左、右、上、下の順
    // For each edge, the inside condition has the form p * t <= q. Edges are left, right, top, bottom.
    const float p[4] = {-dx, dx, -dy, dy};
    const float q[4] = {a.x, last_x - a.x, a.y, last_y - a.y};

    float t_start = 0.0f;
    float t_end = 1.0f;
    for (int i = 0; i < 4; i++) {
        if (p[i] == 0.0f) {
            // 辺と平行な線。外側にあれば、ずっと外
            // A line parallel to an edge. If it is outside, it stays outside.
            if (q[i] < 0.0f) {
                return false;
            }
        } else {
            const float t = q[i] / p[i];
            if (p[i] < 0.0f) {
                t_start = std::max(t_start, t);  // 外から入ってくる位置 / Parameter where the line enters from outside.
            } else {
                t_end = std::min(t_end, t);  // 外へ出ていく位置 / Parameter where the line exits to outside.
            }
        }
    }
    if (t_start > t_end) {
        return false;
    }

    const Vec2 new_a = Vec2{a.x + dx * t_start, a.y + dy * t_start};
    const Vec2 new_b = Vec2{a.x + dx * t_end, a.y + dy * t_end};
    a = new_a;
    b = new_b;
    return true;
}

// 画面の上の線 a → b を、引きの視点の canvas に引く
// Draw screen-space line a → b in the pulled-back canvas view.
void draw_wide_line(Canvas& canvas, Vec2 a, Vec2 b, Color color) {
    Vec2 wide_a = to_wide(canvas, a);
    Vec2 wide_b = to_wide(canvas, b);
    if (clip_line_to_canvas(canvas, wide_a, wide_b)) {
        draw_line(canvas, wide_a, wide_b, color);
    }
}

// 三角形の3辺を、引きの視点に線で引く。色は、画面の枠との関係と、切ってできたかどうかで決める
//   オレンジ … 枠をはみ出している（のりしろモードで、そのまま描かれる三角形）
//   水色 … 切ってできた三角形（枠をはみ出していないもの）
//   暗い青 … 枠の外にある（見えないのに、描く関数まで来た三角形）
//   灰色 … 枠の中にある
// Draw the triangle's three edges in the pulled-back view. Choose colors by whether it is outside the screen rectangle and whether clipping created it. / Orange: extends beyond the rectangle (drawn as-is in guard-band mode). / Cyan: triangle created by clipping and fully inside the rectangle. / Dark blue: outside the rectangle (invisible, but reached the draw function). / Gray: inside the rectangle.
void draw_outline(Canvas& canvas, const ScreenVertex& a, const ScreenVertex& b, const ScreenVertex& c, bool is_cut) {
    const Vec2 p[3] = {to_vec2(a.position), to_vec2(b.position), to_vec2(c.position)};
    const float frame_width = static_cast<float>(canvas.width);
    const float frame_height = static_cast<float>(canvas.height);
    const float min_x = std::min(p[0].x, std::min(p[1].x, p[2].x));
    const float max_x = std::max(p[0].x, std::max(p[1].x, p[2].x));
    const float min_y = std::min(p[0].y, std::min(p[1].y, p[2].y));
    const float max_y = std::max(p[0].y, std::max(p[1].y, p[2].y));

    // 切った点は、枠のふちにぴったり乗る。計算の誤差でわずかに出ても、はみ出しとは見なさない
    // A clipped point lies exactly on the rectangle edge. Ignore tiny rounding errors when deciding whether it extends beyond.
    const float margin = 0.5f;
    const bool is_all_outside = max_x < 0.0f || min_x > frame_width || max_y < 0.0f || min_y > frame_height;
    const bool is_crossing = !is_all_outside && (min_x < -margin || max_x > frame_width + margin || min_y < -margin || max_y > frame_height + margin);

    Color color = from_hex(0x707090);
    if (is_crossing) {
        color = from_hex(0xFF8000);
    } else if (is_cut) {
        color = from_hex(0x00C0FF);
    } else if (is_all_outside) {
        color = from_hex(0x28508C);
    }
    for (int k = 0; k < 3; k++) {
        draw_wide_line(canvas, p[k], p[(k + 1) % 3], color);
    }
}

// mesh の三角形を、1つずつ塗る。裏を向いた三角形は、塗らずに捨てる
// model は、メッシュを世界の中に置く行列（自分の動き）。view_projection は、世界を画面に映す行列（カメラのビュー行列と、透視投影）
// texture は、三角形に貼る画像。mesh が UV を持たないときは、全部の頂点の UV を (0, 0) にする。だから、1色の画像（make_solid_texture）を渡すと、その色で塗れる
// to_light は、面から光へ向かう向き（長さ1）。面ごとに1つの明るさを決めて、画像の色に掛ける
// settings で、切る面を選ぶ。のりしろモードは、#12 の draw_mesh と同じ（丸ごと外の三角形も捨てない）。全部切るモードは、ニアで切ったあとに、残りの5つの面でも切る
// stats には、切った三角形や、塗ったピクセルの数を足していく
// show_clipped が true なら、切ってできた三角形を、色をつけて塗る
// outline_only が true なら、塗らずに、三角形の線を引きの視点に引く（stats には、数えるものがない）
// Fill each mesh triangle, skipping back-facing ones. / model places the mesh in the world (its own transform). view_projection transforms the world to the screen (camera view and perspective projection). / texture is the image on the triangle. If the mesh has no UVs, set all UVs to (0, 0); a solid texture then fills it with that color. / to_light points from the surface toward the light and has length 1. Calculate brightness per face and multiply the image color by it. / settings selects the planes to clip. Guard-band mode matches draw_mesh in #12 and does not reject wholly outside triangles. Clip-all mode clips against the remaining five planes after near clipping. / Add clipped triangle and filled pixel counts to stats. / If show_clipped is true, color triangles created by clipping. / If outline_only is true, do not fill; draw triangle outlines in the pulled-back view (nothing is counted in stats).
void draw_mesh(Canvas& canvas, std::vector<float>& depth_buffer, const Mesh& mesh, const Mat4& model, const Mat4& view_projection, const Texture& texture, Vec3 to_light, const Settings& settings, Stats& stats, bool show_clipped, bool outline_only) {
    const int vertex_count = static_cast<int>(mesh.positions.size());

    // UV が頂点と同じ数だけあるときだけ、使う
    // Use the UVs only when there is one for each vertex.
    const bool has_uv = static_cast<int>(mesh.uvs.size()) == vertex_count;

    // 頂点を先に全部、世界の中の位置と、透視投影まで掛け終わった頂点（w で割る前）にする。1つの頂点は何枚もの三角形が使うので、1回ずつ計算すれば足りる
    // w で割るのは、三角形を切ったあと。割ってしまうと、カメラの後ろの点が、画面の反対側へ飛んでしまうため
    // 法線を求めるときに、世界の中の位置も使うので、頂点と一緒に取っておく
    // Convert all vertices first to world positions and to positions after perspective projection (before dividing by w). Since several triangles can use one vertex, calculate each vertex only once.
    // Divide by w only after clipping the triangles; dividing earlier would send points behind the camera to the opposite side of the screen.
    // Keep each world position with its vertex because it is also needed to find the normal.
    std::vector<Vec3> world;
    std::vector<Vertex> vertices;
    world.reserve(mesh.positions.size());
    vertices.reserve(mesh.positions.size());
    for (int i = 0; i < vertex_count; i++) {
        const Vec3 p = mesh.positions[i];
        const Vec4 placed = model * Vec4{p.x, p.y, p.z, 1.0f};
        world.push_back(Vec3{placed.x, placed.y, placed.z});
        vertices.push_back(Vertex{view_projection * placed, has_uv ? mesh.uvs[i] : Vec2{0.0f, 0.0f}});
    }

    // 切ってできた三角形に塗る色。1枚目と2枚目で色を変えて、2枚以上あることが見えるようにする
    // Fill color for triangles created by clipping. Use different colors for the first and second so multiple results are visible.
    const Texture clipped_first = make_solid_texture(from_hex(0xFF8000));
    const Texture clipped_second = make_solid_texture(from_hex(0x00C0FF));

    // 1つの三角形を切った結果を入れる場所。3つで1つの三角形。三角形ごとに空にして使い回す
    // Storage for the result of clipping one triangle. Three vertices make one triangle. Clear and reuse it for each triangle.
    std::vector<Vertex> pieces;
    std::vector<Vertex> rest_pieces;

    // ニア以外の面のビット。ニアは 0 番目のビット
    // Bitmask for planes other than near. Near is bit 0.
    const int rest_planes = ((1 << plane_count) - 1) & ~1;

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
        stats.triangles++;

        // 3つの頂点が、6つの面のどれの外にあるかを調べる
        // 全部の頂点が同じ面の外にあれば、その三角形は、丸ごと視錐台の外にある。切らなくても、見えないと分かる
        // Check which of the six planes each triangle vertex is outside. / If all vertices are outside the same plane, the triangle is wholly outside the frustum and can be rejected without clipping.
        const int code_a = outside_code(vertices[ia]);
        const int code_b = outside_code(vertices[ib]);
        const int code_c = outside_code(vertices[ic]);
        const int any_code = code_a | code_b | code_c;
        if (any_code == 0) {
            stats.inside++;
        }
        if ((code_a & code_b & code_c) != 0) {
            stats.outside++;
            // 捨てるのは、X キーで選んだときだけ（#12 は捨てない）。捨てなければ、このあと切って、塗る関数まで渡す
            // Reject only when enabled by X (do not reject in #12). Otherwise continue clipping and pass the result to the fill function.
            if (settings.reject_outside) {
                continue;
            }
        }

        // 法線は、世界の中の位置から求める。光の向きも世界の座標で決めているので、そろえるため
        // 切っても、三角形の向きは変わらない。だから、法線も明るさも、切る前の三角形で1回求めれば足りる
        // Find the normal from positions in the world. The light direction is also in world space, so both use the same space.
        // Clipping does not change a triangle's orientation, so calculate its normal and brightness once from the original triangle before clipping.
        const Vec3 normal = face_normal(world[ia], world[ib], world[ic]);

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

        // ニアの面で切る（#12 のまま）。カメラの前にある三角形は、切られずに、そのまま1つ出てくる
        // 後ろにある頂点が1個か2個のとき、辺がニアの面を横切って、新しい頂点ができる
        // Clip at the near plane, as in #12. A triangle entirely in front of the camera passes through unchanged. / With one or two vertices behind it, edges cross the near plane and create new vertices.
        const int behind_count = (is_behind(vertices[ia]) ? 1 : 0) + (is_behind(vertices[ib]) ? 1 : 0) + (is_behind(vertices[ic]) ? 1 : 0);
        bool cut_planes[plane_count] = {};
        cut_planes[0] = (behind_count == 1 || behind_count == 2);
        pieces.clear();
        clip_near(vertices[ia], vertices[ib], vertices[ic], pieces);

        // 全部切るモードは、ここから残りの5つの面でも切る
        // 元の3つの頂点が、5つの面のどれからもはみ出していなければ、ニアで切ってできた頂点も、はみ出さない（面の内側は、まっすぐな境目で区切られているため）。だから、切る必要がない
        // Clip-all mode continues by clipping against the other five planes. / If the original vertices are inside all five, vertices created by near clipping are also inside them because each plane's inside region has a straight boundary. No further clipping is needed.
        if (settings.clip_all && (any_code & rest_planes) != 0) {
            rest_pieces.clear();
            const int near_piece_count = static_cast<int>(pieces.size() / 3);
            for (int k = 0; k < near_piece_count; k++) {
                clip_rest(pieces[k * 3], pieces[k * 3 + 1], pieces[k * 3 + 2], rest_pieces, cut_planes);
            }
            pieces.swap(rest_pieces);
        }

        bool is_cut = false;
        for (int plane = 0; plane < plane_count; plane++) {
            is_cut = is_cut || cut_planes[plane];
        }

        const int piece_count = static_cast<int>(pieces.size() / 3);
        if (piece_count == 0) {
            // のりしろモードで何も残らないのは、3つの頂点が全部ニアの外にあるとき（数え済み）。全部切るモードで残らないのは、切ってみて初めて分かったとき
            // In guard-band mode, an empty result means all three vertices were outside near (already counted). In clip-all mode, it is known only after attempting clipping.
            if (settings.clip_all) {
                stats.vanished++;
            }
            continue;
        }
        if (is_cut) {
            stats.cut++;
            stats.new_triangles += piece_count;
            for (int plane = 0; plane < plane_count; plane++) {
                if (cut_planes[plane]) {
                    stats.cut_by_plane[plane]++;
                }
            }
        }

        // 切ってできた三角形を、1つずつ塗る。ここで初めて、w で割って画面の位置にする
        // Fill each triangle created by clipping. This is where we first divide by w to get screen coordinates.
        for (int k = 0; k < piece_count; k++) {
            const ScreenVertex a = to_screen(canvas, pieces[k * 3]);
            const ScreenVertex b = to_screen(canvas, pieces[k * 3 + 1]);
            const ScreenVertex c = to_screen(canvas, pieces[k * 3 + 2]);

            // 画面の上で反時計回りなら、裏を向いている。塗る前に、ここで捨てる（背面カリング）
            // If a triangle is counterclockwise on screen, it faces backward. Skip it here before filling (back-face culling).
            if (edge_function(to_vec2(a.position), to_vec2(b.position), to_vec2(c.position)) <= 0.0f) {
                continue;
            }
            stats.drawn++;

            if (outline_only) {
                draw_outline(canvas, a, b, c, is_cut);
            } else if (!settings.paint) {
                // 塗らない。ここまでの仕事だけを測るとき
                // Do not fill when measuring only the work done up to this point.
            } else if (show_clipped && is_cut) {
                fill_triangle(canvas, depth_buffer, a, b, c, (k % 2 == 0) ? clipped_first : clipped_second, 1.0f, stats);
            } else {
                fill_triangle(canvas, depth_buffer, a, b, c, texture, light, stats);
            }
        }
    }
}

// 部屋の寸法。#12 と同じ
// 部屋：横も奥行きも 16 の正方形で、真ん中が原点。高さは 4。天井はない（上を向くと、背景の夜空が見える）
// 床と壁は、タイルに分けて作る。床は 6 × 6 個、壁は横に 6 個、縦に 2 個
// Room dimensions, same as #12. / Room: 16 by 16, centered at the origin, 4 units high, no ceiling (the night sky is visible when looking up). / Build the floor and walls from tiles: 6 × 6 floor tiles, and 6 across by 2 high on each wall.
const float room_half = 8.0f;
const float wall_height = 4.0f;
const int tile_count = 6;

// ティーポットの大きさと、回る速さ（1秒あたりのラジアン）
// Teapot size and rotation speed in radians per second
const float teapot_scale = 0.8f;
const float teapot_spin_speed = 0.5f;

// 描くもの全部。モデルと画像
// Everything to draw: the models and images
struct Scene {
    Mesh floor;
    Mesh wall;
    Mesh poster;
    Mesh teapot;
    Texture brick;
    Texture wall_texture;
    Texture doodle;
    Texture teapot_texture;
    bool is_loaded;  // モデルと画像が全部読めたか / Whether all models and images were loaded
};

// モデルと画像を読んで、部屋を作る。ファイルは、作業フォルダ（Visual Studio の F5 なら、プロジェクトのフォルダ）から探す
// コンソールに、モデルの頂点の数など、画像の幅と高さが出る
// Load the models and images, then build the room. Look for files in the working directory (the project folder when you press F5 in Visual Studio).
// Print the model vertex counts and image sizes to the console.
Scene make_scene() {
    Scene scene;
    const bool is_teapot_loaded = load_obj("teapot.obj", scene.teapot);
    const bool is_brick_loaded = load_bmp("brick.bmp", scene.brick);
    const bool is_doodle_loaded = load_bmp("doodle.bmp", scene.doodle);
    const bool is_wall_loaded = load_bmp("wall.bmp", scene.wall_texture);
    scene.is_loaded = is_teapot_loaded && is_brick_loaded && is_doodle_loaded && is_wall_loaded;

    // ティーポットは、UV を持たない。1色の画像（レイトレーサー編 #04 の球と同じずんだ色）を貼って、床や板と同じ描き方で描く
    // The teapot has no UVs. Apply a one-color image (the same zunda green as the sphere in Ray Tracer #04) and draw it the same way as the floor and board.
    scene.teapot_texture = make_solid_texture(from_hex(0xA6E68C));

    // 床：レンガの画像1枚（128 × 64）が、世界の 4 × 2 の広さ。壁：しっくいの画像1枚（64 × 64）が、世界の 2 × 2 の広さ
    // ポスターは、看板の絵の縦横の比に、ほぼ合わせた板。分けない
    // Floor: One 128 x 64 brick image covers 4 x 2 world units. Wall: One 64 x 64 plaster image covers 2 x 2 world units. The poster is an undivided board whose aspect ratio is close to the sign picture.
    scene.floor = make_floor(room_half, room_half, 4.0f, 8.0f, tile_count, tile_count);
    scene.wall = make_board(room_half, wall_height, 8.0f, 2.0f, tile_count, 2);
    scene.poster = make_board(1.2f, 1.8f, 1.0f, 1.0f, 1, 1);
    return scene;
}

// 部屋を描く。板は、手前（-Z）を向いている。4枚の壁は、板を、部屋の内側を向くように回して、四方に置く
// 右の壁（x = 8）は内側（-X）を向くので、y 軸のまわりに 90 度。左の壁は -90 度。手前の壁は 180 度
// ポスターは、奥の壁（z = 8）の少し手前に置く。壁と同じ深さに置くと、どちらが手前か決まらなくなる
// ティーポットの動きは、右から順に、大きさを変える、その場で回す、部屋の中の場所へ動かす
// Draw the room. The board faces forward (-Z). Rotate copies of it so the four walls face inward.
// The right wall (x = 8) faces inward (-X), so rotate it 90 degrees around the y-axis. Rotate the left wall by -90 degrees and the front wall by 180 degrees.
// Place the poster just in front of the far wall (z = 8). At the same depth as the wall, it would be unclear which is in front.
// For the teapot transform, from right to left: scale it, rotate it in place, then move it to its position in the room.
void draw_scene(Canvas& canvas, std::vector<float>& depth_buffer, const Scene& scene, const Mat4& view_projection, float scene_time, const Settings& settings, Stats& stats, bool show_clipped, bool outline_only) {
    // 面から光へ向かう向き。+X が右、+Y が上、-Z が手前
    // 部屋の隅（カメラの最初の位置）から見て、左手前の上に太陽がある。そうすると、最初に見える正面の壁と右の壁が明るくなる
    // Direction from the face toward the light. +X is right, +Y is up, and -Z is toward the camera.
    // From the room corner where the camera starts, the sun is above and to the left-front, so the front and right walls seen first are lit.
    const Vec3 to_light = normalize(Vec3{-0.5f, 0.8f, -0.6f});

    const Mat4 far_wall_model = translate(0.0f, 0.0f, room_half);
    const Mat4 near_wall_model = translate(0.0f, 0.0f, -room_half) * rotate_y(to_radians(180.0f));
    const Mat4 right_wall_model = translate(room_half, 0.0f, 0.0f) * rotate_y(to_radians(90.0f));
    const Mat4 left_wall_model = translate(-room_half, 0.0f, 0.0f) * rotate_y(to_radians(-90.0f));
    const Mat4 poster_model = translate(-3.0f, 1.2f, room_half - 0.02f);
    const Mat4 teapot_model = translate(1.0f, 0.0f, 0.5f) * rotate_y(scene_time * teapot_spin_speed) * scale(teapot_scale);

    draw_mesh(canvas, depth_buffer, scene.floor, identity(), view_projection, scene.brick, to_light, settings, stats, show_clipped, outline_only);
    draw_mesh(canvas, depth_buffer, scene.wall, far_wall_model, view_projection, scene.wall_texture, to_light, settings, stats, show_clipped, outline_only);
    draw_mesh(canvas, depth_buffer, scene.wall, near_wall_model, view_projection, scene.wall_texture, to_light, settings, stats, show_clipped, outline_only);
    draw_mesh(canvas, depth_buffer, scene.wall, right_wall_model, view_projection, scene.wall_texture, to_light, settings, stats, show_clipped, outline_only);
    draw_mesh(canvas, depth_buffer, scene.wall, left_wall_model, view_projection, scene.wall_texture, to_light, settings, stats, show_clipped, outline_only);
    draw_mesh(canvas, depth_buffer, scene.poster, poster_model, view_projection, scene.doodle, to_light, settings, stats, show_clipped, outline_only);
    draw_mesh(canvas, depth_buffer, scene.teapot, teapot_model, view_projection, scene.teapot_texture, to_light, settings, stats, show_clipped, outline_only);
}

// 絵を1枚、最初から描く。背景を塗り、深度バッファを「一番奥」で埋め直してから、部屋を描く。stats は、最初に 0 に戻す
// 読み込めなかったものがあるときは、背景を赤くして知らせる。理由は、コンソールに出ている
// Draw one frame from scratch: clear the background, reset the depth buffer to the farthest value, and then draw the room. Reset stats to 0 first.
// If any asset failed to load, show a red background. The reason is printed to the console.
void render_frame(Canvas& canvas, std::vector<float>& depth_buffer, const Scene& scene, const Mat4& view_projection, float scene_time, const Settings& settings, Stats& stats, bool show_clipped) {
    stats = Stats{};
    std::fill(canvas.pixels.begin(), canvas.pixels.end(), scene.is_loaded ? from_hex(0x101030) : from_hex(0x801818));
    std::fill(depth_buffer.begin(), depth_buffer.end(), 1.0f);
    if (scene.is_loaded) {
        draw_scene(canvas, depth_buffer, scene, view_projection, scene_time, settings, stats, show_clipped, false);
    }
}


// 引きの視点の絵を作る。今の canvas に描いてある普通の絵を、画面の枠の中に縮めて暗く置き、その上に、三角形の線を引く
// 線は、今のモードで塗る関数まで来る三角形（切ったあと。裏向きと、捨てたものは除く）。枠の外にはみ出した部分も、線なら見える
// Draw an overview inset with wireframe triangles.
void draw_wide_view(Canvas& canvas, std::vector<float>& depth_buffer, const Scene& scene, const Mat4& view_projection, float scene_time, const Settings& settings) {
    const std::vector<Color> picture = canvas.pixels;
    std::fill(canvas.pixels.begin(), canvas.pixels.end(), from_hex(0x080818));

    // 普通の絵を縮める。枠の中の1ピクセルごとに、元の絵のどこを見るかを決める（最近傍）
    // Scale the normal image with nearest-neighbor sampling.
    const Vec2 frame_top_left = to_wide(canvas, Vec2{0.0f, 0.0f});
    const Vec2 frame_bottom_right = to_wide(canvas, Vec2{static_cast<float>(canvas.width), static_cast<float>(canvas.height)});
    const int left = static_cast<int>(std::floor(frame_top_left.x));
    const int top = static_cast<int>(std::floor(frame_top_left.y));
    const int right = static_cast<int>(std::ceil(frame_bottom_right.x));
    const int bottom = static_cast<int>(std::ceil(frame_bottom_right.y));
    for (int y = top; y < bottom; y++) {
        for (int x = left; x < right; x++) {
            const int source_x = std::clamp(static_cast<int>((static_cast<float>(x) + 0.5f - frame_top_left.x) / wide_scale), 0, canvas.width - 1);
            const int source_y = std::clamp(static_cast<int>((static_cast<float>(y) + 0.5f - frame_top_left.y) / wide_scale), 0, canvas.height - 1);
            set_pixel(canvas, x, y, scale_color(picture[source_y * canvas.width + source_x], 0.35f));
        }
    }

    // 三角形の線。数えるものはないので、stats は捨てる
    // Draw triangle edges. There is nothing to count, so discard stats.
    Stats unused = {};
    draw_scene(canvas, depth_buffer, scene, view_projection, scene_time, settings, unused, false, true);

    // 画面の枠。線の上に重ねて、白で引く
    // Draw a white border.
    const float frame_width = static_cast<float>(canvas.width);
    const float frame_height = static_cast<float>(canvas.height);
    const Color white = from_hex(0xFFFFFF);
    draw_wide_line(canvas, Vec2{0.0f, 0.0f}, Vec2{frame_width, 0.0f}, white);
    draw_wide_line(canvas, Vec2{frame_width, 0.0f}, Vec2{frame_width, frame_height}, white);
    draw_wide_line(canvas, Vec2{frame_width, frame_height}, Vec2{0.0f, frame_height}, white);
    draw_wide_line(canvas, Vec2{0.0f, frame_height}, Vec2{0.0f, 0.0f}, white);
}

// current の絵と、canvas にある別の絵を比べて、色が違うピクセルを数える。canvas は、current を暗くしたものに変えて、違うピクセルを黄色に光らせる
// Compare the current image with another image on the canvas and count pixels with different colors. Replace the canvas image with a darkened copy of current, then highlight differing pixels in yellow.
int mark_difference(Canvas& canvas, const std::vector<Color>& current) {
    int different = 0;
    for (size_t i = 0; i < current.size(); i++) {
        const Color other = canvas.pixels[i];
        if (current[i].r != other.r || current[i].g != other.g || current[i].b != other.b) {
            different++;
            canvas.pixels[i] = from_hex(0xFFE000);
        } else {
            canvas.pixels[i] = scale_color(current[i], 0.4f);
        }
    }
    return different;
}

// 2枚の絵を比べて、色が違うピクセルを数える。any は少しでも違うもの、big は RGB のどれかが 32 より大きく違うもの
// 塗るルールで決まる境目の1ピクセルと、色がはっきり違う（別の面が見えている）ピクセルを、分けて見るため
// Compare two images and count pixels with different colors. any counts even small differences; big counts pixels where any RGB channel differs by more than 32. This separates one-pixel edge differences caused by the fill rule from clear color differences where a different face is visible.
void count_different(const std::vector<Color>& a, const std::vector<Color>& b, int& any, int& big) {
    any = 0;
    big = 0;
    for (size_t i = 0; i < a.size(); i++) {
        const int dr = std::abs(static_cast<int>(a[i].r) - static_cast<int>(b[i].r));
        const int dg = std::abs(static_cast<int>(a[i].g) - static_cast<int>(b[i].g));
        const int db = std::abs(static_cast<int>(a[i].b) - static_cast<int>(b[i].b));
        const int largest = std::max(dr, std::max(dg, db));
        if (largest > 0) {
            any++;
        }
        if (largest > 32) {
            big++;
        }
    }
}

// 高さ 5 ピクセルの小さな文字。幅は 3 ピクセルが基本で、M と W は 5、N は 4。# のところが点く。数字と、画面に出す言葉に使う字だけ
// 外のフォントや Windows の文字の描き方は使わず、ここに持っておく
// A small bitmap font, 5 pixels tall. Most characters are 3 pixels wide; M and W are 5, and N is 4. The # marks are lit. It includes only digits and the characters used for on-screen text.
// Keep the glyphs here instead of using external fonts or Windows text rendering.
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
    {'A', {" # ", "# #", "###", "# #", "# #"}},
    {'C', {"###", "#  ", "#  ", "#  ", "###"}},
    {'D', {"## ", "# #", "# #", "# #", "## "}},
    {'E', {"###", "#  ", "###", "#  ", "###"}},
    {'F', {"###", "#  ", "###", "#  ", "#  "}},
    {'I', {"###", " # ", " # ", " # ", "###"}},
    {'L', {"#  ", "#  ", "#  ", "#  ", "###"}},
    {'M', {"#   #", "## ##", "# # #", "#   #", "#   #"}},
    {'N', {"#  #", "## #", "# ##", "#  #", "#  #"}},
    {'O', {"###", "# #", "# #", "# #", "###"}},
    {'P', {"###", "# #", "###", "#  ", "#  "}},
    {'R', {"## ", "# #", "## ", "# #", "# #"}},
    {'S', {" ##", "#  ", " # ", "  #", "## "}},
    {'T', {"###", " # ", " # ", " # ", " # "}},
    {'U', {"# #", "# #", "# #", "# #", "###"}},
    {'W', {"#   #", "#   #", "# # #", "## ##", "#   #"}},
    {'X', {"# #", "# #", " # ", "# #", "# #"}},
};
const int glyph_count = static_cast<int>(sizeof(glyphs) / sizeof(glyphs[0]));
const int glyph_height = 5;

// text を、左上が (x, y) の位置から書く。字と字のあいだは 1 ドット空ける。表にない字（空白など）は、3 ドット分の空白にする
// Draw text starting at (x, y). Leave one pixel between characters. Characters not in the table, such as spaces, use three pixels of space.
void draw_text(Canvas& canvas, const char* text, int x, int y, Color color) {
    int cursor = x;
    for (const char* p = text; *p != '\0'; p++) {
        const Glyph* found = nullptr;
        for (int k = 0; k < glyph_count; k++) {
            if (glyphs[k].character == *p) {
                found = &glyphs[k];
            }
        }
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

// 今のモードの名前。画面に出す短いものと、コンソールに出す長いもの
// Short and long mode names.
const char* short_mode_name(const Settings& settings) {
    if (settings.clip_all) {
        return settings.reject_outside ? "ALL OUT" : "ALL";
    }
    return settings.reject_outside ? "NEAR OUT" : "NEAR";
}

const char* long_mode_name(const Settings& settings) {
    if (settings.clip_all) {
        return settings.reject_outside ? "clip all 6 planes (near, far, right, left, top, bottom), after throwing away the triangles entirely outside one plane" : "clip all 6 planes (near, far, right, left, top, bottom), without throwing anything away first";
    }
    return settings.reject_outside ? "clip the near plane only (guard band), after throwing away the triangles entirely outside one plane" : "clip the near plane only (guard band). same as #12";
}

// 画面の左上に、1フレームで数えた数を書く。後ろを暗くして、背景の絵の上でも読めるようにする
// show_difference が true なら、一番下に、もう一方のモードの絵と色が違うピクセルの数を足す
// Show the per-frame counts at the top left. Darken the area behind them so they remain readable over the image.
// If show_difference is true, add the count of pixels whose colors differ from the other mode at the bottom.
void draw_hud(Canvas& canvas, const Settings& settings, const Stats& stats, double frame_ms, bool show_difference, int different_pixels) {
    const int line_height = glyph_height + 2;
    const int line_count = show_difference ? 6 : 5;
    fill_rect(canvas, 0, 0, 46, line_count * line_height + 2, from_hex(0x000000));

    const Color white = from_hex(0xF0F0F0);
    char text[32];
    int y = 2;
    draw_text(canvas, short_mode_name(settings), 2, y, from_hex(0xFFE000));
    y += line_height;
    std::snprintf(text, sizeof(text), "CUT %d", stats.cut);
    draw_text(canvas, text, 2, y, white);
    y += line_height;
    std::snprintf(text, sizeof(text), "NEW %d", stats.new_triangles);
    draw_text(canvas, text, 2, y, white);
    y += line_height;
    std::snprintf(text, sizeof(text), "OUT %d", stats.outside);
    draw_text(canvas, text, 2, y, white);
    y += line_height;
    std::snprintf(text, sizeof(text), "PIX %lld", stats.shaded_pixels);
    draw_text(canvas, text, 2, y, white);
    y += line_height;
    std::snprintf(text, sizeof(text), "MS %.1f", frame_ms);
    draw_text(canvas, text, 2, y, white);
    y += line_height;
    if (show_difference) {
        std::snprintf(text, sizeof(text), "DIF %d", different_pixels);
        draw_text(canvas, text, 2, y, from_hex(0xFFE000));
    }
}

// 今の状態を、画面の下の小さな四角の印で示す。選ばれているものだけ明るい
// 左から順に、1（全部切る）、2（ニアだけ）、X（丸ごと外を捨てる）、V（引きの視点）、C（色をつける）、T（自動で歩く）、F（違いを光らせる）、M（数えている間）
// Show the current settings in small square markers at the bottom of the screen. Only the selected ones are bright.
// From left to right: 1 (clip all), 2 (near only), X (reject triangles entirely outside), V (pulled-back view), C (add color), T (walk automatically), F (highlight differences), and M (while counting).
void draw_marks(Canvas& canvas, const Settings& settings, bool wide, bool show_clipped, bool touring, bool show_difference, bool measuring) {
    const Color lit = from_hex(0xF0F0F0);
    const Color dim = from_hex(0x40405A);
    const bool states[8] = {settings.clip_all, !settings.clip_all, settings.reject_outside, wide, show_clipped, touring, show_difference, measuring};
    const int y = canvas.height - 6;
    for (int k = 0; k < 8; k++) {
        fill_rect(canvas, 2 + k * 10, y, 8, 4, states[k] ? lit : dim);
    }
}

// 自動で歩く道の、途中の姿勢。time はその姿勢になる秒数。角度は度
// 姿勢と姿勢のあいだは、位置も角度も、まっすぐ（一次式で）つなぐ。同じ時刻なら、いつも同じ姿勢になる
// A camera pose along the automatic path. time is the time in seconds for that pose, and angles are in degrees.
// Interpolate position and angles linearly between poses, so the same time always gives the same pose.
struct TourPose {
    float time;
    float x;
    float z;
    float yaw_degrees;
    float pitch_degrees;
};

// 道：最初の位置（#12 と同じ）から、ティーポットのすぐ横をすり抜ける。奥の壁（ポスターの前）に 0.4 まで近づき、振り返って下を向いて歩く。左の壁に近づき、壁に沿って最初の位置に戻る
// 戻ったときの姿勢が、最初の姿勢と同じなので、くり返して歩ける。目の高さは 1.6 のまま
// Camera path: start at the #12 position, pass right beside the teapot, approach to 0.4 from the far wall (in front of the poster), turn around, and walk while looking down. Approach the left wall and follow it back to the starting point.
// The ending pose matches the starting pose, so the path loops. Keep eye height at 1.6.
const TourPose tour_poses[] = {
    {0.0f, -5.0f, -6.0f, 40.0f, 0.0f},
    {1.0f, -3.4f, -3.4f, 32.0f, 0.0f},
    {2.7f, -0.7f, 1.0f, 32.0f, 0.0f},
    {4.2f, 1.7f, 4.8f, 32.0f, 0.0f},
    {6.0f, -1.5f, 6.5f, 0.0f, 0.0f},
    {7.5f, -3.0f, 7.6f, 0.0f, 0.0f},
    {8.5f, -3.0f, 7.6f, 0.0f, 0.0f},
    {11.0f, -3.0f, 5.6f, 180.0f, 20.0f},
    {13.0f, -3.0f, 1.0f, 180.0f, 30.0f},
    {15.5f, -7.3f, -1.0f, 270.0f, 0.0f},
    {17.5f, -7.3f, -5.8f, 180.0f, 0.0f},
    {20.5f, -5.0f, -6.0f, 40.0f, 0.0f},
};
const int tour_pose_count = static_cast<int>(sizeof(tour_poses) / sizeof(tour_poses[0]));
const float camera_height = 1.6f;

// 道を1周するのにかかる秒数
// Duration of the camera path.
float tour_length() {
    return tour_poses[tour_pose_count - 1].time;
}

// 道の上の、time 秒の時点のカメラ。道の長さを超えたら、最初から数え直す
// Place the camera at time and wrap around at the end.
Camera tour_camera(float time) {
    const float t = std::fmod(time, tour_length());
    int i = 0;
    while (i + 2 < tour_pose_count && t >= tour_poses[i + 1].time) {
        i++;
    }
    const TourPose& from = tour_poses[i];
    const TourPose& to = tour_poses[i + 1];
    const float f = (t - from.time) / (to.time - from.time);
    return Camera{
        Vec3{from.x + (to.x - from.x) * f, camera_height, from.z + (to.z - from.z) * f},
        to_radians(from.yaw_degrees + (to.yaw_degrees - from.yaw_degrees) * f),
        to_radians(from.pitch_degrees + (to.pitch_degrees - from.pitch_degrees) * f),
    };
}

// 道を歩いて数えるときの設定。0.25 秒ごとの姿勢で、4つの設定を試す
// Settings for sampling the camera path.
const float measure_interval = 0.25f;
const int config_count = 4;
const Settings configs[config_count] = {{true, true, true}, {false, false, true}, {false, true, true}, {true, false, true}};
const char* const config_names[config_count] = {"clip all 6 planes (OUT)", "near only (same as #12)", "near only (OUT)", "clip all 6 planes, no OUT"};
const int measure_repeats = 3;
const int geometry_repeats = 5;

// 設定ごとの、道を歩いた間の合計。平均は、合計を姿勢の数で割る
// Group results by setting and compute the average.
struct Total {
    double cut;
    double new_triangles;
    double outside;
    double inside;
    double vanished;
    double drawn;
    double tested_pixels;
    double covered_pixels;
    double shaded_pixels;
    double milliseconds;
    double geometry_milliseconds;  // 塗らずに、切るところまでの時間 / Time spent up to clipping, without drawing.
    double cut_by_plane[plane_count];
    int max_cut;
    int max_new_triangles;
    int max_outside;
    // 全部切るモードの絵と、色が少しでも違うピクセル
    // Pixels whose colors differ at all from the image in full-clip mode.
    double different_any;  
    // 全部切るモードの絵と、色がはっきり違うピクセル
    // Pixels whose colors differ clearly from the image in full-clip mode.
    double different_big;  
    int max_different_any;
    int max_different_big;
};

// 1つの姿勢で、すべての設定それぞれの絵を描いて、数と時間を total に足す
// 時間は、同じ絵を何回か描いた中で一番短いもの。ほかの処理に邪魔された回を、避けるため
// For one pose, draw every setting and add the counts and times to the totals.
// Use the shortest time from several draws of the same image to avoid runs disturbed by other work.
void measure_pose(Canvas& canvas, std::vector<float>& depth_buffer, const Scene& scene, const Mat4& view_projection, float scene_time, Total totals[]) {
    std::vector<Color> pictures[config_count];
    for (int c = 0; c < config_count; c++) {
        Stats stats = {};
        double best_ms = 0.0;
        for (int repeat = 0; repeat < measure_repeats; repeat++) {
            const auto start = std::chrono::steady_clock::now();
            render_frame(canvas, depth_buffer, scene, view_projection, scene_time, configs[c], stats, false);
            const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
            best_ms = (repeat == 0) ? ms : std::min(best_ms, ms);
        }
        pictures[c] = canvas.pixels;

        // 塗らずに、切るところまでの時間
        // Time spent up to clipping, without drawing.
        Settings geometry_only = configs[c];
        geometry_only.paint = false;
        double best_geometry_ms = 0.0;
        for (int repeat = 0; repeat < geometry_repeats; repeat++) {
            Stats unused = {};
            const auto start = std::chrono::steady_clock::now();
            render_frame(canvas, depth_buffer, scene, view_projection, scene_time, geometry_only, unused, false);
            const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
            best_geometry_ms = (repeat == 0) ? ms : std::min(best_geometry_ms, ms);
        }

        Total& total = totals[c];
        total.cut += stats.cut;
        total.new_triangles += stats.new_triangles;
        total.outside += stats.outside;
        total.inside += stats.inside;
        total.vanished += stats.vanished;
        total.drawn += stats.drawn;
        total.tested_pixels += static_cast<double>(stats.tested_pixels);
        total.covered_pixels += static_cast<double>(stats.covered_pixels);
        total.shaded_pixels += static_cast<double>(stats.shaded_pixels);
        total.milliseconds += best_ms;
        total.geometry_milliseconds += best_geometry_ms;
        for (int plane = 0; plane < plane_count; plane++) {
            total.cut_by_plane[plane] += stats.cut_by_plane[plane];
        }
        total.max_cut = std::max(total.max_cut, stats.cut);
        total.max_new_triangles = std::max(total.max_new_triangles, stats.new_triangles);
        total.max_outside = std::max(total.max_outside, stats.outside);

        // 全部切るモード（0 番）の絵との違い
        // Difference from the image in full-clip mode (mode 0).
        if (c > 0) {
            int any = 0;
            int big = 0;
            count_different(pictures[0], pictures[c], any, big);
            total.different_any += any;
            total.different_big += big;
            total.max_different_any = std::max(total.max_different_any, any);
            total.max_different_big = std::max(total.max_different_big, big);
        }
    }
}

// 道を歩いて数えた結果の表を、コンソールに出す
// Print the table of results from walking the path to the console.
void print_measurements(const Total totals[], int pose_count) {
    const double n = static_cast<double>(pose_count);
    std::printf("measured %d poses on the tour (every %.2f s, %.1f s in all). all numbers are per frame, averaged over the poses\n", pose_count, static_cast<double>(measure_interval), static_cast<double>(tour_length()));
    std::printf("time is the best of %d runs for each pose (compare only the numbers from one build: Debug with Debug). geom ms: the time without painting (transform, clip, cull, set up)\n", measure_repeats);
    std::printf("%-28s %6s %6s %6s %6s %9s %10s %10s %8s %8s\n", "", "cut", "new", "out", "drawn", "tested px", "covered px", "shaded px", "ms", "geom ms");
    for (int c = 0; c < config_count; c++) {
        const Total& t = totals[c];
        std::printf("%-28s %6.1f %6.1f %6.1f %6.1f %9.0f %10.0f %10.0f %8.2f %8.2f\n", config_names[c], t.cut / n, t.new_triangles / n, t.outside / n, t.drawn / n, t.tested_pixels / n, t.covered_pixels / n, t.shaded_pixels / n, t.milliseconds / n, t.geometry_milliseconds / n);
    }
    std::printf("%-28s %6s %6s %6s\n", "max in one frame", "cut", "new", "out");
    for (int c = 0; c < config_count; c++) {
        const Total& t = totals[c];
        std::printf("%-28s %6d %6d %6d\n", config_names[c], t.max_cut, t.max_new_triangles, t.max_outside);
    }
    std::printf("triangles that need no clipping at all (inside every plane), per frame: %.1f. vanished after clipping: %.2f (clip all 6 planes, OUT), %.2f (clip all 6 planes, no OUT)\n", totals[0].inside / n, totals[0].vanished / n, totals[3].vanished / n);
    std::printf("triangles cut by each plane, per frame, in the clip all 6 planes mode:");
    for (int plane = 0; plane < plane_count; plane++) {
        std::printf("  %s %.1f", plane_names[plane], totals[0].cut_by_plane[plane] / n);
    }
    std::printf("\n");
    std::printf("triangles cut by each plane, per frame, in the near only mode:        ");
    for (int plane = 0; plane < plane_count; plane++) {
        std::printf("  %s %.1f", plane_names[plane], totals[1].cut_by_plane[plane] / n);
    }
    std::printf("\n");
    std::printf("pictures compared with the clip all 6 planes (OUT) picture (pixels per frame, out of %d):\n", 320 * 180);
    for (int c = 1; c < config_count; c++) {
        const Total& t = totals[c];
        std::printf("  %-28s differ at all: average %.2f, max %d.  differ by more than 32: average %.3f, max %d\n", config_names[c], t.different_any / n, t.max_different_any, t.different_big / n, t.max_different_big);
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

// 今のモードと、1フレームで数えた数を、コンソールに出す
// Print the current mode and the counts for this frame to the console.
void print_report(const Settings& settings, const Stats& stats, double frame_ms) {
    std::printf("mode: %s\n", long_mode_name(settings));
    std::printf("  triangles %d: inside every plane %d, outside (all 3 vertices outside one plane) %d, cut %d -> %d new triangles, vanished after clipping %d\n", stats.triangles, stats.inside, stats.outside, stats.cut, stats.new_triangles, stats.vanished);
    std::printf("  cut by plane:");
    for (int plane = 0; plane < plane_count; plane++) {
        std::printf("  %s %d", plane_names[plane], stats.cut_by_plane[plane]);
    }
    std::printf("\n");
    std::printf("  triangles handed to fill_triangle %d. pixels: tested %lld, covered %lld, shaded %lld\n", stats.drawn, stats.tested_pixels, stats.covered_pixels, stats.shaded_pixels);
    std::printf("  time %.2f ms (average of the last frames)\n", frame_ms);
}


int main() {
    Canvas canvas(320, 180, 4);  // 320×180 の絵を、4倍に拡大して表示する / Display a 320x180 image enlarged 4 times.

    // モデルと画像を読んで、部屋を作る
    // Load the models and images, then build the room.
    const Scene scene = make_scene();

    // 透視投影の行列。画面に映る範囲を決める。毎フレーム変わらないので、ループの外で1回だけ作る
    // 縦の視野角は 50 度。ニアは 0.1、ファーは 100。#07 から、この値を使っている
    // Perspective projection matrix. It sets what is visible on screen. It does not change per frame, so build it once outside the loop.
    // The vertical field of view is 50 degrees. Near is 0.1 and far is 100. These values have been used since #07.
    const float aspect = static_cast<float>(canvas.width) / static_cast<float>(canvas.height);
    const Mat4 projection = perspective(to_radians(50.0f), aspect, 0.1f, 100.0f);

    // カメラ。部屋の隅に立って、ティーポットのほうを向いて始める。目の高さは 1.6。#12 と同じ
    // Camera. Start in a room corner, facing the teapot, at eye height 1.6. Same as #12.
    const Camera start_camera = {Vec3{-5.0f, camera_height, -6.0f}, to_radians(40.0f), 0.0f};
    Camera camera = start_camera;

    // 歩く速さ（1秒あたりに進む距離）、見回す速さ、上下に見回せる限り。#12 と同じ
    // Move speed in units per second, look speed, and the vertical look limit. Same as #12.
    const float walk_speed = 3.0f;
    const float mouse_sensitivity = 0.003f;
    const float key_turn_speed = 1.0f;
    const float max_pitch = to_radians(89.0f);

    // 深度バッファ。画面のピクセル1つにつき、深度を1つ覚えておく。canvas.pixels と同じ数・同じ並び
    // Depth buffer. Store one depth value for each screen pixel, in the same count and order as canvas.pixels.
    std::vector<float> depth_buffer(canvas.width * canvas.height, 1.0f);

    // 今の切り方。最初は、のりしろモード（#12 のまま）
    // Current clipping mode. Start in guard-band mode, as in #12.
    Settings settings = {false, false, true};
    bool wide = false;
    bool show_difference = false;
    bool touring = false;
    bool paused = false;
    float tour_time = 0.0f;
    bool was_down[256] = {};

    // 1フレームで数えた数と、時間（最近のフレームの平均）。時間は、設定を切り替えたら、数え直す
    // Counts for one frame and time (average over recent frames). Reset the time when the setting changes.
    Stats stats = {};
    double frame_ms = 0.0;
    bool has_frame_ms = false;
    int different_pixels = 0;

    // 道を歩いて数えている途中か。数えている間は、1フレームに1つの姿勢で数える。設定やカメラは、変えさせない
    // Whether a path run is in progress. During the run, sample one pose per frame and lock the settings and camera.
    bool measuring = false;
    int measure_step = 0;
    const int measure_count = static_cast<int>(tour_length() / measure_interval);
    Total totals[config_count] = {};

    // 今のフレームの数を、コンソールに出すか
    // Whether to print the current frame counts to the console.
    bool report = true;

    std::printf("W A S D: walk   mouse drag or arrow keys: look around   Esc: quit\n");
    std::printf("1: clip all 6 planes (throws away the triangles entirely outside one plane first)   2: near plane only (guard band, same as #12)   X: throw away those triangles first, or not\n");
    std::printf("V: wide view (draw the triangles beyond the frame)   C (hold): color the clipped triangles   F: show pixels that differ from the other mode\n");
    std::printf("T: walk the tour automatically   Space: pause the tour   R: back to the start   I: print the numbers   M: measure the whole tour and print a table\n");

    while (canvas.update()) {
        if (canvas.is_key_down(key_escape)) {
            break;
        }

        // モードの切り替え。押された瞬間だけ反応する。数えている間は、変えない
        // Switch modes only when the key is first pressed. Do not change modes during a run.
        const bool is_1 = key_pressed(canvas, '1', was_down);
        const bool is_2 = key_pressed(canvas, '2', was_down);
        const bool is_x = key_pressed(canvas, 'X', was_down);
        const bool is_v = key_pressed(canvas, 'V', was_down);
        const bool is_f = key_pressed(canvas, 'F', was_down);
        const bool is_t = key_pressed(canvas, 'T', was_down);
        const bool is_m = key_pressed(canvas, 'M', was_down);
        const bool is_r = key_pressed(canvas, 'R', was_down);
        const bool is_i = key_pressed(canvas, 'I', was_down);
        const bool is_space = key_pressed(canvas, key_space, was_down);
        if (!measuring) {
            if (is_1) {
                settings = Settings{true, true, true};
                report = true;
                has_frame_ms = false;
            }
            if (is_2) {
                settings = Settings{false, false, true};
                report = true;
                has_frame_ms = false;
            }
            if (is_x) {
                settings.reject_outside = !settings.reject_outside;
                report = true;
                has_frame_ms = false;
            }
            if (is_v) {
                wide = !wide;
            }
            if (is_f) {
                show_difference = !show_difference;
            }
            if (is_t) {
                touring = !touring;
                tour_time = 0.0f;
                paused = false;
                std::printf("tour: %s\n", touring ? "on (walking the fixed route from the start)" : "off");
            }
            if (is_r) {
                camera = start_camera;
                tour_time = 0.0f;
            }
            if (is_space && touring) {
                paused = !paused;
                std::printf("tour paused: %s\n", paused ? "yes" : "no");
            }
        }
        if (is_i) {
            report = true;
        }
        if (is_m && !measuring) {
            measuring = true;
            measure_step = 0;
            for (int c = 0; c < config_count; c++) {
                totals[c] = Total{};
            }
            std::printf("measuring: walking the tour in %d steps, drawing each pose with %d settings...\n", measure_count, config_count);
        }

        // カメラと、ティーポットの回る角度に使う時刻
        // 自動で歩くときは、道の上の位置が、時刻だけで決まる。歩く速さが PC によって違っても、同じ道、同じ向きになる
        // 数えている間は、1フレームごとに道の上を一定の間隔で進める（時間は PC の速さに関係なく、決まった姿勢で数えるため）
        // Time used for the camera and teapot rotation.
        // During automatic motion, time alone sets the position on the path. The path and facing stay the same even if PCs run at different speeds.
        // During a run, move by a fixed step each frame so every pose is sampled regardless of PC speed.
        const float dt = std::min(canvas.delta_time, 0.1f);
        float scene_time = canvas.time;
        if (measuring) {
            scene_time = static_cast<float>(measure_step) * measure_interval;
            camera = tour_camera(scene_time);
        } else if (touring) {
            if (!paused) {
                tour_time += dt;
            }
            scene_time = tour_time;
            camera = tour_camera(tour_time);
        } else {
            // マウスで見回す。左ボタンを押している間だけ（ドラッグ）。#12 と同じ
            // Look around with the mouse only while the left button is held (drag). Same as #12.
            if (canvas.is_mouse_down(0)) {
                camera.yaw += canvas.mouse_dx * mouse_sensitivity;
                camera.pitch += canvas.mouse_dy * mouse_sensitivity;
            }

            // 矢印キーでも見回せる。マウスと違って、一定の速さで回る
            // You can also look around with the arrow keys. Unlike the mouse, they turn at a constant speed.
            if (canvas.is_key_down(key_right)) {
                camera.yaw += key_turn_speed * dt;
            }
            if (canvas.is_key_down(key_left)) {
                camera.yaw -= key_turn_speed * dt;
            }
            if (canvas.is_key_down(key_down)) {
                camera.pitch += key_turn_speed * dt;
            }
            if (canvas.is_key_down(key_up)) {
                camera.pitch -= key_turn_speed * dt;
            }

            // 真上と真下の手前で止める
            // Stop just before looking straight up or down.
            camera.pitch = std::clamp(camera.pitch, -max_pitch, max_pitch);

            // 歩く向きは、ヨーだけから作る。ピッチは使わない。上を向いたまま歩いても、空へ飛んでいかない
            // Build the walking direction from yaw only. Ignore pitch so looking up does not make the camera fly into the sky.
            const Vec3 forward = {std::sin(camera.yaw), 0.0f, std::cos(camera.yaw)};
            const Vec3 right = {std::cos(camera.yaw), 0.0f, -std::sin(camera.yaw)};
            if (canvas.is_key_down('W')) {
                camera.position = camera.position + forward * (walk_speed * dt);
            }
            if (canvas.is_key_down('S')) {
                camera.position = camera.position - forward * (walk_speed * dt);
            }
            if (canvas.is_key_down('D')) {
                camera.position = camera.position + right * (walk_speed * dt);
            }
            if (canvas.is_key_down('A')) {
                camera.position = camera.position - right * (walk_speed * dt);
            }
        }

        // カメラが動くので、毎フレーム、ビュー行列を作り直す
        // The camera moves, so rebuild the view matrix every frame.
        const Mat4 view_projection = projection * make_view(camera);

        // C キーを押している間だけ、切ってできた三角形に色をつける
        // Color the clipped triangles only while the C key is held.
        const bool show_clipped = canvas.is_key_down('C');

        if (measuring) {
            // 1つの姿勢で、すべての設定を試す。画面には、最後に描いた絵が残る
            // Test every setting at one pose. Leave the last image on screen.
            if (scene.is_loaded) {
                measure_pose(canvas, depth_buffer, scene, view_projection, scene_time, totals);
            }
            measure_step++;

            // 進み具合を、画面の下の細い棒で示す
            // Show progress with a thin bar at the bottom of the screen.
            const int bar_width = (canvas.width - 4) * measure_step / measure_count;
            fill_rect(canvas, 2, canvas.height - 10, bar_width, 2, from_hex(0xFFE000));

            if (measure_step >= measure_count) {
                measuring = false;
                print_measurements(totals, measure_count);
            }
        } else {
            // 絵を作る部分の時間を測る。画面に映す処理（present）や、数字を書く処理は含めない
            // Measure image rendering only. Do not include presenting the image or drawing the numbers.
            const auto start = std::chrono::steady_clock::now();
            render_frame(canvas, depth_buffer, scene, view_projection, scene_time, settings, stats, show_clipped);
            const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();

            // 最近のフレームの平均。新しい値を 1 割だけ混ぜていく。設定を変えた直後は、新しい値から始める
            // Average recent frames by blending in 10% of the new value. Start with the new value after a setting change.
            frame_ms = has_frame_ms ? frame_ms * 0.9 + ms * 0.1 : ms;
            has_frame_ms = true;

            // F：もう一方のモードで同じ絵を描いて、違うピクセルを光らせる
            // 相手は、切る面だけが違うモード。丸ごと外を捨てるかどうかは、今のまま
            // F: draw the same image in the other mode and highlight differing pixels.
            // The other mode changes only the clipping planes. Keep the current setting for discarding fully outside triangles.
            if (show_difference && scene.is_loaded) {
                const std::vector<Color> current = canvas.pixels;
                const Settings other = Settings{!settings.clip_all, settings.reject_outside, true};
                Stats other_stats = {};
                render_frame(canvas, depth_buffer, scene, view_projection, scene_time, other, other_stats, false);
                different_pixels = mark_difference(canvas, current);
            }

            if (wide && scene.is_loaded) {
                draw_wide_view(canvas, depth_buffer, scene, view_projection, scene_time, settings);
            }

            draw_hud(canvas, settings, stats, frame_ms, show_difference, different_pixels);

            if (report) {
                print_report(settings, stats, frame_ms);
                if (show_difference) {
                    std::printf("  pixels that differ from the other mode: %d\n", different_pixels);
                }
                report = false;
            }
        }

        draw_marks(canvas, settings, wide, show_clipped, touring, show_difference, measuring);

        canvas.present();
    }
}
