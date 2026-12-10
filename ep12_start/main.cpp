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

// 画像を、画面の (left, top) から、そのままの大きさで並べる。1テクセルが1ピクセルになる
// 3D にする前に、画像が正しく読めたか（向き、色、行の詰め物）を、目で確かめるための表示
// Copy the image at its original size starting at screen position (left, top). One texel becomes one pixel.
// Use this debug view to check by eye that the image was read correctly (orientation, colors, and row padding) before using it in 3D.
void draw_texture(Canvas& canvas, const Texture& texture, int left, int top) {
    for (int y = 0; y < texture.height; y++) {
        for (int x = 0; x < texture.width; x++) {
            set_pixel(canvas, left + x, top + y, texture.texels[y * texture.width + x]);
        }
    }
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

// UV を、色として見られる 0〜255 に直す。u が大きいほど赤く、v が大きいほど緑になる。目に見えない UV を、目に見える色にして確かめるための表示
// 画像を貼るときと同じ繰り返しにしてある。だから、模様を1回並べるごとに、色が黒に戻る
// Convert UV to a color from 0 to 255 so we can see it. Larger u values are redder, and larger v values are greener. This debug view makes invisible UVs visible.
// Use the same wrapping as for the texture. The color returns to black at the start of each repeat.
Color uv_to_color(float u, float v) {
    const float r = (u - std::floor(u)) * 255.0f;
    const float g = (v - std::floor(v)) * 255.0f;
    return Color{
        static_cast<uint8_t>(r + 0.5f),  // + 0.5 で四捨五入する / Add 0.5 to round to the nearest integer.
        static_cast<uint8_t>(g + 0.5f),
        0,
    };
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

// a, b, c を頂点とする三角形の中を、画像で塗る
// 頂点は、画面の上の位置（ピクセル）と深度、1 / w、UV を持つ
// 頂点は、画面の上で時計回りに並べる。反時計回りだと面積がマイナスになり、何も塗られない
// 塗る色は、UV の位置の画像の色に、面の明るさ light（0〜1）を掛けたもの。show_uv が true なら、画像の代わりに UV を色にして塗る
// depth_buffer は、ピクセルごとに、今までに塗ったものの中で一番手前の深度を覚えておく表。canvas.pixels と同じ並びで、(x, y) は depth_buffer[y * canvas.width + x]
// Fill the triangle with vertices a, b, and c using the image.
// Each vertex stores its screen position (in pixels), depth, 1 / w, and UV.
// Order vertices clockwise on screen. A counterclockwise order gives a negative area, so nothing is filled.
// The fill color is the texture color at the interpolated UV, multiplied by face brightness light (0 to 1). When show_uv is true, fill with UV as color instead of the image.
// depth_buffer stores the nearest depth drawn so far for each pixel. It uses the same order as canvas.pixels, where (x, y) is depth_buffer[y * canvas.width + x].
void fill_triangle(Canvas& canvas, std::vector<float>& depth_buffer, const ScreenVertex& a, const ScreenVertex& b, const ScreenVertex& c, const Texture& texture, float light, bool show_uv) {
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
                // 重心座標。辺の値を面積で割ると、合計がちょうど 1 になる3つの数になる
                // b0 は a の割合。a に近いほど、a の向かい側の辺 b → c が作る三角形が大きくなるため
                // （w は、あとで出てくる「奥行き」の名前に使う。割合は b0, b1, b2 と呼ぶ）
                // Barycentric coordinates. Dividing the edge values by the area gives three weights that add up to exactly 1.
                // b0 is the weight for a. The closer the point is to a, the larger the triangle formed with the opposite edge b -> c.
                // (We use w for "depth" later, so call the weights b0, b1, and b2.)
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

                    Color color = {};
                    if (show_uv) {
                        color = uv_to_color(u, v);
                    } else {
                        // 画像から色を取って、面の明るさを掛ける
                        // Sample a color from the image and multiply it by the face brightness.
                        color = scale_color(sample_nearest(texture, u, v), light);
                    }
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

// ここに、カメラを足す
//   Camera    … カメラの位置と、向き（左右のヨー、上下のピッチ）を持つ構造体
//   make_view … カメラの動きの逆を世界に掛けて、世界をカメラから見た位置に直す行列（ビュー行列）を作る関数
// Add the camera here. Camera is a structure that stores the camera's position and orientation (yaw left/right and pitch up/down). make_view creates a view matrix by applying the inverse camera movement to the world, placing it as seen from the camera.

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
// カメラの後ろ（w が 0 以下）の点は、ここでは正しく扱えない。#12 で片付ける
// Divide by w to get screen pixel positions and depth. vertex is the point after perspective projection.
// In the returned position, x and y are screen pixel positions, and z is depth after dividing by w (0 at the near plane, 1 at the far plane).
// Points behind the camera (w <= 0) are not handled correctly here. We will fix this in #12.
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

// ここに、この回で書く関数を足す
//   is_behind … 頂点が、ニアの面よりカメラの側（後ろ）にあるかを返す関数
//   lerp      … 2つの頂点の間を、同じ割合で混ぜる関数。位置も UV も混ぜる
//   cut_edge  … 2つの頂点の間の、ある点を返す関数（この回の後半で書く）
//   clip_near … この回の後半で書く、三角形を整える関数。できた三角形を out に足す
// Add the functions written in this episode here. is_behind checks whether a vertex is behind the near plane. lerp blends two vertices by the same amount, including position and UV. cut_edge returns a point between two vertices (written in the second half). clip_near clips a triangle (written in the second half) and appends the resulting triangles to out.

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

// この回で、make_floor と make_board を、タイルに分けて作る形に書き換える
//   cells_x、cells_z（板は cells_x、cells_y）… 何個のタイルに分けるか。1つのタイルは、四角形（三角形2つ）。(1, 1) なら、今までの大きな四角形と同じ
//   頂点は、格子に並べる。位置も UV も、角から角へ、まっすぐ（一次式で）変える。だから、見た目は変わらない
//   大きな三角形のままだと、カメラが部屋の中にいるとき、1つの三角形が、カメラの前から後ろまでまたがってしまう。タイルに分けると、またがるのは、カメラのすぐ近くのタイルだけになる
//   make_board には、さらに repeat_u と repeat_v を足す。UV を 0〜1 でなく、0〜repeat_u、0〜repeat_v にして、小さな画像を繰り返して貼る。壁のように大きな板に使う
// Rewrite make_floor and make_board to create tiled surfaces in this episode. cells_x and cells_z (cells_x and cells_y for a board) give the number of tiles. Each tile is a quad (two triangles); (1, 1) matches the old large quad. Arrange vertices in a grid and interpolate positions and UVs linearly between corners, so the appearance stays the same. A large triangle could span from in front of the camera to behind it when the camera is inside the room; tiling limits this to tiles near the camera. Add repeat_u and repeat_v to make_board, using UV ranges 0 to those values to repeat a small image across a large board.

// 寝かせた床の四角形（三角形2つ）。y = 0 の平らな面で、真ん中が原点。横は x が -half_width〜half_width、奥行きは z が -half_depth〜half_depth
// UV は、右へ 0〜repeat_u、奥へ 0〜repeat_v と変わる。1 を超えると、画像が繰り返される
// 頂点は、上から見て時計回りに並べる（表が上を向く）
// A flat floor made of a quad (two triangles), lying at y = 0 with its center at the origin. It spans x = -half_width to half_width and z = -half_depth to half_depth.
// UV increases from 0 to repeat_u as we move right, and from 0 to repeat_v as we move away. Values above 1 repeat the image.
// Order the vertices clockwise when viewed from above, so the front faces up.
Mesh make_floor(float half_width, float half_depth, float repeat_u, float repeat_v) {
    Mesh mesh;
    mesh.positions = {
        Vec3{-half_width, 0.0f, -half_depth},  // 手前・左 / Front left.
        Vec3{-half_width, 0.0f, half_depth},  // 奥・左 / Back left.
        Vec3{half_width, 0.0f, half_depth},  // 奥・右 / Back right.
        Vec3{half_width, 0.0f, -half_depth},  // 手前・右 / Front right.
    };
    mesh.uvs = {
        Vec2{0.0f, 0.0f},
        Vec2{0.0f, repeat_v},
        Vec2{repeat_u, repeat_v},
        Vec2{repeat_u, 0.0f},
    };
    // 四角形を、対角線で三角形2つに分ける
    // Split the quad into two triangles along a diagonal.
    mesh.indices = {0, 1, 2, 0, 2, 3};
    return mesh;
}

// 立てた板の四角形（三角形2つ）。底の真ん中が原点で、カメラのほう（手前、-Z）を向く
// UV は、画像の左上が板の左上、右下が板の右下になるように、0〜1 を割り当てる
// A standing quad (two triangles). Its bottom center is at the origin, and it faces the camera (toward the front, -Z).
// Assign UVs from 0 to 1 so the image's top left maps to the board's top left, and its bottom right maps to the board's bottom right.
Mesh make_board(float half_width, float height) {
    Mesh mesh;
    mesh.positions = {
        Vec3{-half_width, 0.0f, 0.0f},  // 下・左 / Bottom left.
        Vec3{-half_width, height, 0.0f},  // 上・左 / Top left.
        Vec3{half_width, height, 0.0f},  // 上・右 / Top right.
        Vec3{half_width, 0.0f, 0.0f},  // 下・右 / Bottom right.
    };
    mesh.uvs = {
        Vec2{0.0f, 1.0f},
        Vec2{0.0f, 0.0f},
        Vec2{1.0f, 0.0f},
        Vec2{1.0f, 1.0f},
    };
    mesh.indices = {0, 1, 2, 0, 2, 3};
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

// この回で、draw_mesh を書き換える
// 頂点は、ScreenVertex にしてしまわずに、w で割る前の Vertex のまま取っておく（理由は、この回の途中で分かる）
// 三角形ごとに、clip_near で整えてから、1つずつ to_screen で画面の位置にして、塗る
// 法線と光の明るさは、いまと同じく、三角形ごとに1回だけ求める
// 確かめ用の色の切り替え（show_clipped）を足す
// Rewrite draw_mesh in this episode. Keep vertices as Vertex before dividing by w instead of converting them to ScreenVertex; the reason becomes clear later in this episode. Clip each triangle with clip_near, then convert the resulting triangles to screen positions with to_screen and fill them. As before, calculate the normal and light brightness once per triangle. Add a debug color toggle (show_clipped).

// mesh の三角形を、1つずつ塗る。裏を向いた三角形は、塗らずに捨てる
// model は、メッシュを世界の中に置く行列（自分の動き）。view_projection は、世界を画面に映す行列（世界の傾きと押し出し、透視投影）
// texture は、三角形に貼る画像。mesh が UV を持たないときは、全部の頂点の UV を (0, 0) にする。だから、1色の画像（make_solid_texture）を渡すと、その色で塗れる
// to_light は、面から光へ向かう向き（長さ1）。面ごとに1つの明るさを決めて、画像の色に掛ける
// show_uv が true なら、画像の代わりに UV を色にして塗る
// Fill each triangle in mesh. Skip triangles facing backward.
// model is the matrix that places the mesh in the world (its own motion). view_projection maps the world to the screen (world rotation and translation, then perspective projection).
// texture is the image to apply to the triangles. If mesh has no UVs, set every vertex UV to (0, 0). Passing a one-color image (make_solid_texture) then fills it with that color.
// to_light is the unit direction from the surface to the light. Choose one brightness for each face and multiply it by the image color.
// When show_uv is true, fill with UV as color instead of the image.
void draw_mesh(Canvas& canvas, std::vector<float>& depth_buffer, const Mesh& mesh, const Mat4& model, const Mat4& view_projection, const Texture& texture, Vec3 to_light, bool show_uv) {
    const int vertex_count = static_cast<int>(mesh.positions.size());

    // UV が頂点と同じ数だけあるときだけ、使う
    // Use the UVs only when there is one for each vertex.
    const bool has_uv = static_cast<int>(mesh.uvs.size()) == vertex_count;

    // 頂点を先に全部、世界の中の位置と、画面の位置・深度・1 / w にする。1つの頂点は何枚もの三角形が使うので、1回ずつ計算すれば足りる
    // 法線を求めるときに、世界の中の位置も使うので、画面の位置と一緒に取っておく
    // Convert every vertex to its position in the world, its screen position and depth, and 1 / w first. Since several triangles can use one vertex, calculate each vertex only once.
    // Keep its world position along with its screen position because we need the world position to find the normal.
    std::vector<Vec3> world;
    std::vector<ScreenVertex> screen;
    world.reserve(mesh.positions.size());
    screen.reserve(mesh.positions.size());
    for (int i = 0; i < vertex_count; i++) {
        const Vec3 p = mesh.positions[i];
        const Vec4 placed = model * Vec4{p.x, p.y, p.z, 1.0f};
        world.push_back(Vec3{placed.x, placed.y, placed.z});

        // 頂点に、UV を持たせる。w で割る前の位置と一緒に運んで、to_screen で割る
        // Store UVs in each vertex. Carry them with the position before dividing by w, then divide in to_screen.
        const Vertex vertex = {view_projection * placed, has_uv ? mesh.uvs[i] : Vec2{0.0f, 0.0f}};
        screen.push_back(to_screen(canvas, vertex));
    }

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

        const ScreenVertex& a = screen[ia];
        const ScreenVertex& b = screen[ib];
        const ScreenVertex& c = screen[ic];

        // 画面の上で反時計回りなら、裏を向いている。塗る前に、ここで捨てる（背面カリング）
        // If a triangle is counterclockwise on screen, it faces backward. Skip it here before filling (back-face culling).
        if (edge_function(to_vec2(a.position), to_vec2(b.position), to_vec2(c.position)) <= 0.0f) {
            continue;
        }

        // 法線は、世界の中の位置から求める。光の向きも世界の座標で決めているので、そろえるため
        // モデルの座標のまま求めると、モデルが回っても法線が回らない。そうすると、光がモデルと一緒に回って見える
        // Find the normal from positions in the world. The light direction is also in world space, so both use the same space.
        // If we find the normal in model space, it will not rotate with the model. Then the light will appear to turn with it.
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

        fill_triangle(canvas, depth_buffer, a, b, c, texture, light, show_uv);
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

    // 深度は 1 の近くに詰まる。ニア 0.1・ファー 100 だと、この場面は、どこも 0.98〜0.996 ほどに収まる
    // そのまま 0〜255 の灰色にすると、ほぼ真っ白で見分けがつかない。見つけた範囲だけを、黒〜灰色に引き伸ばして見る
    // 深度がなぜ詰まるのかは、のちの番外編で（Zファイティングと深度の精度）
    // 一番奥の灰色は、背景の真っ白と見分けがつくように、255 ではなく 200 で止める
    // Depth values cluster near 1. With a near plane of 0.1 and a far plane of 100, every part of this scene has a depth around 0.98 to 0.996.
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

    // モデルと画像を読む。ファイルは、作業フォルダ（Visual Studio の F5 なら、プロジェクトのフォルダ）から探す
    // コンソールに、モデルの頂点の数など、画像の幅と高さが出る
    // Load the model and images. Look for the files in the working directory (for F5 in Visual Studio, this is the project folder).
    // Print the model vertex count and the image width and height in the console.
    Mesh teapot_mesh;
    const bool is_teapot_loaded = load_obj("teapot.obj", teapot_mesh);
    Texture brick;
    const bool is_brick_loaded = load_bmp("brick.bmp", brick);
    Texture doodle;
    const bool is_doodle_loaded = load_bmp("doodle.bmp", doodle);
    // この回で、ここに、壁の画像（wall.bmp）の読み込みを足す。読めたかどうかの調べにも、足す
    // Add loading of the wall image (wall.bmp) here in this episode, including the load check.

    // 1つでも読めなかったときは、背景を赤くして知らせる。理由は、コンソールに出ている
    // If any file fails to load, show a red background. The console explains why.
    const bool is_loaded = is_teapot_loaded && is_brick_loaded && is_doodle_loaded;
    const Color background = is_loaded ? from_hex(0x101030) : from_hex(0x801818);

    // ティーポットは、UV を持たない。1色の画像（レイトレーサー編 #04 の球と同じずんだ色）を貼って、床や板と同じ描き方で描く
    // The teapot has no UVs. Apply a one-color image (the same zunda green as the sphere in Ray Tracer #04) and draw it the same way as the floor and board.
    const Texture teapot_texture = make_solid_texture(from_hex(0xA6E68C));

    // この回で、ここ（床と板）を、部屋に差し替える
    //   部屋は、横も奥行きも 16 の正方形で、高さは 4。床を、部屋の広さにする。壁は、板を4枚。ポスターは、看板の絵を貼った板を1枚
    //   壁は、板を、部屋の内側を向くように回して、四方に置く（板は手前を向いて作るので、回すのは壁の位置を決めるときでよい）
    // 床：横 12、奥行き 16 の四角形。レンガの画像1枚（128 × 64）が、世界の 4 × 2 の広さ。だから UV は、右へ 0〜3、奥へ 0〜8
    // 板：横 5、高さ 3.75 の四角形。看板の絵（82 × 62）の縦横の比に、ほぼ合わせてある
    // In this episode, replace the floor and board with a room. The room is a 16-by-16 square, 4 units high. Make the floor room-sized, use four boards for the walls, and add one board with the sign picture as a poster. Rotate the wall boards inward and place them on the four sides. The floor is a 12-by-16 quad; one 128 x 64 brick image covers 4 x 2 world units, so UVs run 0–3 to the right and 0–8 into the room. Each board is 5 by 3.75, roughly matching the aspect ratio of Zundamon's doodle (82 x 62).
    const Mesh floor_mesh = make_floor(6.0f, 8.0f, 3.0f, 8.0f);
    const Mesh board_mesh = make_board(2.5f, 3.75f);

    // この回で、to_light の向きを、部屋に合わせて変える。最初にカメラから見える壁が、明るくなるようにする
    // 面から光へ向かう向き。面から見て、右上の手前に光源がある。+X が右、+Y が上、-Z が手前
    // #10 の (1, 1, 0) だと、カメラのほうを向いた板が、環境光だけの暗い色になる。手前からも少し当てて、床（上向き）と板（手前向き）の両方に光が当たるようにした
    // In this episode, change to_light to fit the room so the walls first seen from the camera are bright. The light points from the surface toward the upper right and front: +X is right, +Y is up, and -Z is toward the camera. With #10's (1, 1, 0), a camera-facing board receives only dim ambient light. Add front light so both the upward-facing floor and front-facing boards are lit.
    const Vec3 to_light = normalize(Vec3{1.0f, 2.0f, -3.0f});

    // 透視投影の行列。画面に映る範囲を決める。毎フレーム変わらないので、ループの外で1回だけ作る
    // 縦の視野角は 50 度。ニアは 0.1、ファーは 100。この先の回でも、この値を使う
    // Perspective projection matrix. It sets the visible range. Since it does not change each frame, create it once outside the loop.
    // The vertical field of view is 50 degrees. The near plane is 0.1 and the far plane is 100. We use these values in later episodes too.
    const float aspect = static_cast<float>(canvas.width) / static_cast<float>(canvas.height);
    const Mat4 projection = perspective(to_radians(50.0f), aspect, 0.1f, 100.0f);

    // この回で、ここ（camera_height、camera_distance、camera_tilt と、view、view_projection）を、カメラに差し替える
    //   Camera を1つ作る。位置は、目の高さ 1.6。向きは、ヨーとピッチ。ビュー行列は、カメラが動くので、毎フレーム、ループの中で作り直す（make_view）
    //   歩く速さ、見回す速さ、上下に見回せる限り（真上・真下の少し手前）を決める。ニアは 0.1 のまま
    // カメラは、床から camera_height の高さにいて、床の真ん中（原点）から camera_distance だけ手前にいて、camera_tilt 度だけ見下ろす
    // カメラを動かす代わりに、世界のほうを動かす。右の行列から順に、世界を下げ、奥へ押し出し、傾ける
    // 床の真ん中から角までは 10。camera_distance がそれより大きいので、床が回っても、床の一部がカメラの後ろに回り込まない
    // カメラの後ろにある面を正しく扱うのは、#12 で作る。camera_distance を 10 より小さくするときは、床を止めて（floor_spin_speed を 0 にして）、床の手前のふち（8）より大きくしておく
    // Replace camera_height, camera_distance, camera_tilt, view, and view_projection with a Camera in this episode. Create one Camera at eye height 1.6, with yaw and pitch. Since the camera moves, rebuild the view matrix (make_view) inside the loop every frame. Set walking speed, look speed, and pitch limits just short of straight up or down; keep the near plane at 0.1. The camera is camera_height above the floor, camera_distance in front of its center, and tilted down by camera_tilt degrees. Move the world instead of the camera: lower it, move it away, then tilt it. Keep camera_distance greater than 10 so the rotating floor cannot pass behind the camera. We will handle surfaces behind the camera in #12; if camera_distance is less than 10, stop the floor and keep it greater than its near edge (8).
    const float camera_height = 4.0f;
    const float camera_distance = 12.5f;
    const float camera_tilt = 14.0f;
    const Mat4 view = rotate_x(to_radians(-camera_tilt)) * translate(0.0f, -camera_height, camera_distance);

    // 世界の中の位置を、画面の位置にする行列。毎フレーム変わらないので、ここで1回だけ掛け合わせる
    // 法線と光は、この行列を掛ける前の「世界の座標」で計算するので、モデルの動きとは別にしておく
    // A matrix that maps world positions to screen positions. Since it does not change each frame, multiply it once here.
    // Keep it separate from the model motion because normals and light are calculated in world space before applying this matrix.
    const Mat4 view_projection = projection * view;

    // ティーポットの大きさ。teapot.obj は、y が 0〜2.43 で、底が y = 0 にある。だから、そのまま床の上に立つ
    // Teapot size. teapot.obj has y from 0 to 2.43, with its bottom at y = 0, so it stands on the floor as is.
    const float teapot_scale = 0.9f;

    // 深度バッファ。画面のピクセル1つにつき、深度を1つ覚えておく。canvas.pixels と同じ数・同じ並び
    // 1.0 は「一番奥」。どんなものを塗っても、これより手前になる
    // Depth buffer. Store one depth value per screen pixel, with the same count and order as canvas.pixels.
    // 1.0 means "farthest back." Every object we draw is closer than that.
    std::vector<float> depth_buffer(canvas.width * canvas.height, 1.0f);

    // true にすると、色の絵の代わりに、深度バッファの中身を白黒で映す
    // When true, show the depth buffer as a grayscale image instead of the color image.
    const bool show_depth = false;

    // true にすると、画像の代わりに、UV を色にして映す（u が赤、v が緑）。UV が正しく混ざっているかを、目で確かめるための表示
    // When true, show UV as color instead of the image (u is red, v is green). This debug view lets us check by eye that UVs are interpolated correctly.
    const bool show_uv = false;

    // true にすると、3D の代わりに、読み込んだ画像を、画面の左上にそのまま並べる。読み込みが正しいかを、目で確かめるための表示
    // When true, show the loaded image as is at the top left of the screen instead of showing the 3D scene. This debug view lets us check that it was read correctly.
    const bool show_texture = false;

    // この回で、floor_spin_speed は使わなくなる。部屋は動かないで、カメラが動く。ティーポットだけ、ゆっくり回す
    // 床とティーポットが回る速さ（1秒あたりのラジアン）。0 にすると止まる。UV の色をじっくり見るときに使う
    // In this episode, floor_spin_speed is no longer used. The room stays still while the camera moves, and only the teapot rotates slowly. Rotation speed for the floor and teapot, in radians per second. Set it to 0 to stop them; useful when inspecting UV colors.
    const float floor_spin_speed = 0.3f;
    const float teapot_spin_speed = 0.8f;

    while (canvas.update()) {
        // この回で、ここに、キーとマウスで camera を動かす処理を足す
        //   時間：1フレームの時間（delta_time）を掛けて、PC の速さに関係なく同じ速さで動かす
        //   見回す：マウスは、左ボタンを押している間だけ。右へ動かすと右を向き、下へ動かすと下を向く。矢印キーでも見回せる。ピッチは ±89 度で止める
        //   歩く：W と S で前後、A と D で左右。向きは、ヨーだけから作る（上を向いたまま歩いても、空へ飛ばない）
        //   Esc で終わる。C を押している間だけ、切った三角形に色をつける（show_clipped）
        // 起動してからの秒数。角度（ラジアン）に使う
        // Add code here to move the camera with the keyboard and mouse. Multiply movement by delta_time so speed is independent of PC speed. Look around with the mouse only while the left button is held: moving right looks right, and moving down looks down. Arrow keys also look around; clamp pitch to +/-89 degrees. Walk with W/S forward and backward, and A/D sideways. Use yaw only for the movement direction so looking up does not make you fly. Esc exits. While C is held, color clipped triangles (show_clipped). The final line means seconds since startup, used for angles in radians.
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

        if (show_texture) {
            // 3D の代わりに、読み込んだ画像を、左上に2枚並べる
            // Show two copies of the loaded image at the top left instead of the 3D scene.
            draw_texture(canvas, brick, 4, 4);
            draw_texture(canvas, doodle, brick.width + 8, 4);
        } else if (is_loaded) {
            // この回で、ここから draw_mesh までを、部屋を描く書き方に差し替える
            //   draw_mesh に、show_clipped を渡す。床、壁4枚、ポスター、ティーポットの順に描く
            // 読み込めたときだけ描く。画像が空だと、色を取れない
            // 床は、原点（床の真ん中）のまわりで回る。板とティーポットは、床の上に立って、回らない（ティーポットは、その場で回る）
            // ティーポットの動きは、右から順に、大きさを変える、その場で回す、床の上の場所へ動かす
            // In this episode, replace the code from here through draw_mesh with code that draws the room. Pass show_clipped to draw_mesh. Draw the floor, four walls, poster, and teapot in that order. Draw only after successful loading; an empty image has no color to sample. The floor rotates around the origin. The walls and teapot stand on it and do not rotate (the teapot spins in place). The teapot transform, from right to left, scales it, rotates it in place, then moves it to its position on the floor.
            const Mat4 floor_model = rotate_y(time * floor_spin_speed);
            const Mat4 board_model = translate(-3.6f, 0.0f, -1.0f);
            const Mat4 teapot_model = translate(3.5f, 0.0f, 1.0f) * rotate_y(time * teapot_spin_speed) * scale(teapot_scale);

            draw_mesh(canvas, depth_buffer, floor_mesh, floor_model, view_projection, brick, to_light, show_uv);
            draw_mesh(canvas, depth_buffer, board_mesh, board_model, view_projection, doodle, to_light, show_uv);
            draw_mesh(canvas, depth_buffer, teapot_mesh, teapot_model, view_projection, teapot_texture, to_light, show_uv);
        }

        if (show_depth) {
            draw_depth_buffer(canvas, depth_buffer);
        }

        canvas.present();
    }
}
