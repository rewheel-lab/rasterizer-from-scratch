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

// 色に、白を amount だけ足す。0 なら変わらず、1 なら真っ白になる
// ツヤは、物の色を通さずに、光がそのまま目に入る。だから、色に掛けるのではなく、白を足す
// 足すと 255 を超える。uint8_t に入りきらず壊れた色になるので、scale_color と同じく 255 で止める
// Add amount of white to a color. At 0 it stays the same; at 1 it becomes pure white.
// A specular highlight reaches the eye without passing through the object's color. So add white instead of multiplying the color.
// The result can exceed 255 and not fit in uint8_t, so clamp it to 255, as in scale_color.
Color add_white(Color color, float amount) {
    const float r = std::min(static_cast<float>(color.r) + 255.0f * amount, 255.0f);
    const float g = std::min(static_cast<float>(color.g) + 255.0f * amount, 255.0f);
    const float b = std::min(static_cast<float>(color.b) + 255.0f * amount, 255.0f);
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

// 2×2 の、市松模様の画像を作る。左上と右下が a、右上と左下が b
// テクスチャから色を取り出す方法が、正しいかを確かめるための道具。画像が小さいほど、境目の混ざり方が、画面いっぱいに大きく見える
// Create a 2x2 checkerboard image. The top-left and bottom-right cells are a; the other two are b.
// This test image checks whether texture sampling is correct. Smaller images make the blending at cell boundaries easier to see across the screen.
Texture make_checker_texture(Color a, Color b) {
    Texture texture;
    texture.width = 2;
    texture.height = 2;
    // 上の行の左から右へ、次に下の行の左から右へ
    // Go from left to right across the top row, then left to right across the next row.
    texture.texels = {a, b, b, a};  
    return texture;
}

// 2つの色（a と b）を、1行ごとに交互に並べた、size × size の横縞の画像を作る。一番上の行が a
// 床に貼ると、縞が奥へ並ぶ。遠くでは、1ピクセルに縞が何本も入る。画像を小さくするときの混ぜ方を確かめるための道具
// Create a size x size image with horizontal stripes alternating colors a and b, one row at a time. The top row is a.
// When placed on the floor, the stripes recede into the distance. Far away, several stripes fit in one pixel. This test image checks how colors are blended when an image is minified.
Texture make_stripe_texture(Color a, Color b, int size) {
    Texture texture;
    texture.width = size;
    texture.height = size;
    texture.texels.assign(size * size, a);
    for (int y = 1; y < size; y += 2) {
        for (int x = 0; x < size; x++) {
            texture.texels[y * size + x] = b;
        }
    }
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

// ミップマップの全部の段を、画面の (left, top) から、左から右へ、0段目から順に並べる。1テクセルが1ピクセルになる
// 上の端をそろえて、段のあいだに4ピクセルずつ空ける。半分ずつ小さくなっていく様子を、目で確かめるための表示
// Draw every mip level on screen from (left, top), from left to right and starting at level 0. One texel maps to one pixel.
// Align the top edges and leave 4 pixels between levels. This debug view shows how each level gets smaller by half.
void draw_mipmaps(Canvas& canvas, const std::vector<Texture>& mips, int left, int top) {
    int x = left;
    for (const Texture& mip : mips) {
        draw_texture(canvas, mip, x, top);
        x += mip.width + 4;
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

// 画像の (x, y) 番のテクセルの色を返す。番号が画像の外にはみ出していたら、反対側へ回して読む（繰り返し。#11 と同じ）
// % は、マイナスの数に使うと、マイナスの余りを返す（-1 % 128 は -1）。そのまま番号にすると、画像の外を読んでしまう
// だから、幅（高さ）を足してから、もう一度 % する。-1 なら、127 になる
// Return the color of texel (x, y). If the index is outside the image, wrap around to the other side (same as #11).
// When used with a negative number, % returns a negative remainder (-1 % 128 is -1). Using it as an index would read outside the image.
// Add the width or height, then use % again. For example, -1 becomes 127.
Color texel(const Texture& texture, int x, int y) {
    const int wrapped_x = (x % texture.width + texture.width) % texture.width;
    const int wrapped_y = (y % texture.height + texture.height) % texture.height;
    return texture.texels[wrapped_y * texture.width + wrapped_x];
}

// 色 a と色 b の間を、割合 t（0 で a、1 で b）で混ぜる。#04 で、頂点の色を混ぜたのと同じ式
// 0〜255 の整数のまま混ぜる。混ぜた答えは小数になるので、四捨五入して uint8_t に戻す
// （lerp は、あとの Vertex を混ぜる関数に使っているので、別の名前にしている）
// Blend colors a and b by amount t (0 gives a, 1 gives b), using the same formula as vertex-color interpolation in #04.
// Blend as integers from 0 to 255. The result can be fractional, so round it back to uint8_t.
// Use a different name because lerp is used later for blending Vertex values.
Color mix_color(Color a, Color b, float t) {
    const float red = static_cast<float>(a.r) + (static_cast<float>(b.r) - static_cast<float>(a.r)) * t;
    const float green = static_cast<float>(a.g) + (static_cast<float>(b.g) - static_cast<float>(a.g)) * t;
    const float blue = static_cast<float>(a.b) + (static_cast<float>(b.b) - static_cast<float>(a.b)) * t;
    return Color{
        static_cast<uint8_t>(red + 0.5f),  // + 0.5 で四捨五入する / Add 0.5 to round to the nearest integer.
        static_cast<uint8_t>(green + 0.5f),
        static_cast<uint8_t>(blue + 0.5f),
    };
}

// バイリニア：UV の位置のまわりにある4つのテクセルを、近さに応じて混ぜて返す
// 最近傍（sample_nearest）は、境目でパキッと色が変わる。バイリニアは、横に混ぜて、縦に混ぜるので、なめらかに変わる
// Bilinear filtering: blend the four texels around the UV position according to their distance.
// Nearest sampling (sample_nearest) changes color sharply at the boundary. Bilinear filtering blends horizontally, then vertically, for a smooth change.
Color sample_bilinear(const Texture& texture, float u, float v) {
    // 繰り返し（ラップ）：sample_nearest と同じ。整数の部分を引いて、小数部分だけを使う
    // floor は、マイナスの数も小さいほうへ切り捨てる。だから、マイナスでも 0〜1 に収まる
    // Wrap the coordinates, as in sample_nearest: remove the integer part and keep the fractional part.
    // floor rounds negative values down, so the result stays between 0 and 1 even for negative inputs.
    const float wrapped_u = u - std::floor(u);
    const float wrapped_v = v - std::floor(v);

    // テクセル単位の位置にする。テクセルは、0 番が 0〜1、1 番が 1〜2 の範囲を受け持ち、中心は +0.5 の位置にある（ピクセルと同じ）
    // 色を混ぜるときは、テクセルの中心どうしの間を混ぜる。だから、0.5 を引いて、「0 番の中心が 0、1 番の中心が 1」になる位置にそろえる
    // Use texel-space coordinates. Texel 0 covers 0 to 1, texel 1 covers 1 to 2, and their centers are at +0.5 (just like pixels).
    // When blending colors, interpolate between texel centers. Subtract 0.5 so the centers of texels 0 and 1 are at positions 0 and 1.
    const float x = wrapped_u * static_cast<float>(texture.width) - 0.5f;
    const float y = wrapped_v * static_cast<float>(texture.height) - 0.5f;

    // 左上のテクセルの番号（ix, iy）と、そこから右（下）へ、どれだけ進んでいるか（fx, fy。0〜1）
    // 4つのテクセルは、(ix, iy)、右の (ix + 1, iy)、下の (ix, iy + 1)、右下の (ix + 1, iy + 1)。左の端では ix が -1 になるが、texel が反対側へ回す
    // Top-left texel index (ix, iy) and the distance to the right and down from it (fx, fy, from 0 to 1).
    // The four texels are (ix, iy), right (ix + 1, iy), below (ix, iy + 1), and bottom-right (ix + 1, iy + 1). At the left edge ix is -1, but texel wraps to the other side.
    const float x0 = std::floor(x);
    const float y0 = std::floor(y);
    const float fx = x - x0;
    const float fy = y - y0;
    const int ix = static_cast<int>(x0);
    const int iy = static_cast<int>(y0);

    // 上の2つを横に混ぜ、下の2つを横に混ぜる。できた2つを、縦に混ぜる
    // Blend the top two horizontally and the bottom two horizontally, then blend those results vertically.
    const Color top = mix_color(texel(texture, ix, iy), texel(texture, ix + 1, iy), fx);
    const Color bottom = mix_color(texel(texture, ix, iy + 1), texel(texture, ix + 1, iy + 1), fx);
    return mix_color(top, bottom, fy);
}

// 画像を、画面の (left, top) から、width × height ピクセルの四角形に、引き伸ばして並べる
// 画面のピクセルごとに、四角形の中での位置を UV（0〜1）にして、sample_bilinear で色を取る。画像より大きく映すので、テクセルの間の混ざり方が見える
// 3D を通さないので、光や透視補正と切り離して、混ぜ方だけを確かめられる
// Stretch the image into a width × height rectangle on the screen, starting at (left, top).
// For each screen pixel, map its position in the rectangle to UV coordinates (0–1), then get its color with sample_bilinear. Since the image is enlarged, blending between texels is easy to see.
// This bypasses 3D, so it lets us check filtering by itself, without lighting or perspective correction.
void draw_texture_stretched(Canvas& canvas, const Texture& texture, int left, int top, int width, int height) {
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            // ピクセルの代表は、真ん中（+0.5）の点
            // Represent a pixel by its center point (+0.5).
            const float u = (static_cast<float>(x) + 0.5f) / static_cast<float>(width);
            const float v = (static_cast<float>(y) + 0.5f) / static_cast<float>(height);
            set_pixel(canvas, left + x, top + y, sample_bilinear(texture, u, v));
        }
    }
}

// 4つの色の平均を返す。合計を4で割る
// Return the average of four colors. Divide their sum by 4.
Color average_color(Color a, Color b, Color c, Color d) {
    return Color{
        // + 2 で四捨五入する（4 で割るので、半分の 2 を足す）
        // Round to the nearest integer by adding 2 (we divide by 4, so add half of 4).
        static_cast<uint8_t>((a.r + b.r + c.r + d.r + 2) / 4),  
        static_cast<uint8_t>((a.g + b.g + c.g + d.g + 2) / 4),
        static_cast<uint8_t>((a.b + b.b + c.b + d.b + 2) / 4),
    };
}

// 画像を、半分の大きさにして返す。2×2 のテクセルを1つにまとめて、4つの色の平均にする
// 2のべき乗の大きさ（128、64、32……）の画像は、ずっと割り切れて、きれいに半分になる
// 幅（高さ）が奇数のときは、半分の端数を切り捨てる（看板の絵の 82 × 62 は、41 × 31 の次が 20 × 15）。余った端の1列（1行）は、読まない
// 幅（高さ）が 1 の画像は、その向きには、もう半分にできない。このとき、右（下）のテクセルを読むと、texel が反対側へ回すので、同じ列（行）をもう一度読む。同じものを平均しても、答えは変わらない
// Return an image at half size. Combine each 2×2 texel block into one texel by averaging its four colors.
// Images with power-of-two dimensions (128, 64, 32, ...) divide evenly at each step.
// For an odd width or height, drop the fractional half (the 82 × 62 sign picture becomes 41 × 31, then 20 × 15). Ignore the extra final column or row.
// An image with width or height 1 cannot shrink further in that direction. In that case, texel wraps around and reads the same column or row again. Averaging identical values does not change the result.
Texture make_half_texture(const Texture& src) {
    Texture half;
    half.width = std::max(src.width / 2, 1);
    half.height = std::max(src.height / 2, 1);
    half.texels.assign(half.width * half.height, Color{0, 0, 0});
    for (int y = 0; y < half.height; y++) {
        for (int x = 0; x < half.width; x++) {
            const Color a = texel(src, x * 2, y * 2);
            const Color b = texel(src, x * 2 + 1, y * 2);
            const Color c = texel(src, x * 2, y * 2 + 1);
            const Color d = texel(src, x * 2 + 1, y * 2 + 1);
            half.texels[y * half.width + x] = average_color(a, b, c, d);
        }
    }
    return half;
}

// ミップマップを作る。元の画像から、半分ずつ縮めた画像を、1×1 になるまで作って、段ごとに並べた配列にして返す
// mips[0] が元の画像（0段目）、mips[1] がその半分（1段目）、mips[2] がさらに半分（2段目）……
// 全部の段を足しても、元の画像の 4/3 倍の大きさで済む（1 + 1/4 + 1/16 + …… は 4/3 に近づく）
// Build a mipmap by repeatedly halving the source image until it is 1 × 1. Return the levels in an array.
// mips[0] is the source image (level 0), mips[1] is half its size (level 1), mips[2] is half again (level 2), and so on.
// All levels together use only about 4/3 the source image size (1 + 1/4 + 1/16 + ... approaches 4/3).
std::vector<Texture> make_mipmaps(const Texture& base) {
    std::vector<Texture> mips;
    mips.push_back(base);
    while (mips.back().width > 1 || mips.back().height > 1) {
        const Texture half = make_half_texture(mips.back());
        mips.push_back(half);
    }
    return mips;
}

// トライリニア：段の番号 level（小数）の前後の2つの段から、バイリニアで色を取って、level の小数部分の割合で混ぜる
// level が 2.3 なら、2段目と3段目を、7 : 3 で混ぜる。そうすると、段が切り替わるところで、ぼやけ方が急に変わらない
// level は、0 〜 最後の段の番号の間で渡す
// Trilinear filtering: sample the two mip levels around the fractional level, using bilinear filtering, then blend by the fractional part of level.
// For level 2.3, blend levels 2 and 3 in a 7:3 ratio. This avoids a sudden change in blur when switching levels.
// Pass a level from 0 to the index of the last level.
Color sample_trilinear(const std::vector<Texture>& mips, float u, float v, float level) {
    const int max_level = static_cast<int>(mips.size()) - 1;
    const int level0 = static_cast<int>(std::floor(level));
    // 一番小さい段では、次の段がないので、同じ段を2回読む
    // At the smallest level, there is no next level, so read the same level twice.
    const int level1 = std::min(level0 + 1, max_level);  
    const float t = level - static_cast<float>(level0);
    return mix_color(sample_bilinear(mips[level0], u, v), sample_bilinear(mips[level1], u, v), t);
}

// ミップの段の番号を、色にして返す。0段目が赤、1段目が黄、2段目が緑、3段目が水色、4段目が青、5段目が紫、6段目が橙、7段目が白
// 目に見えない「どの段を使ったか」を、目に見える色にして確かめるための表示。表にない段の番号は、最後の白にする
// Return the mip level as a color: level 0 is red, 1 yellow, 2 green, 3 cyan, 4 blue, 5 purple, 6 orange, and 7 white.
// This debug view makes the otherwise invisible choice of mip level visible. Use white for level indices not listed here.
Color mip_level_to_color(int level) {
    const Color colors[8] = {
        from_hex(0xFF0000),
        from_hex(0xFFFF00),
        from_hex(0x00FF00),
        from_hex(0x00FFFF),
        from_hex(0x0000FF),
        from_hex(0xA020F0),
        from_hex(0xFF8000),
        from_hex(0xFFFFFF),
    };
    return colors[std::clamp(level, 0, 7)];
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

// 法線の長さを、白黒の色にして見る。長さが 1 なら真っ白で、短いほど暗い
// 混ぜた法線が 1 より短くなる量は、ほんの少し（0.01 ほど）。そのまま 0〜255 にすると、どこも真っ白に見えて、差が分からない
// だから、1 からの差を 30 倍にして、1 から引く。長さ 0.97 で真っ黒になる
// Show normal length as grayscale. Length 1 is white; shorter lengths are darker.
// The blended normal is only slightly shorter than 1 (about 0.01). Mapping it directly to 0–255 would make everything look white and hide differences.
// So multiply the difference from 1 by 30 and subtract it from 1. A length of 0.97 becomes black.
Color length_to_color(float len) {
    const float gray = std::clamp(1.0f - (1.0f - len) * 30.0f, 0.0f, 1.0f);
    const uint8_t value = static_cast<uint8_t>(gray * 255.0f + 0.5f);
    return Color{value, value, value};
}

// 確かめ用の表示の切り替え。true にした表示では、画像の代わりに、確かめたいものを色にして塗る
// 表示が増えるたびに、fill_triangle と draw_mesh の引数が増えないよう、1つにまとめて渡す
// Debug-view settings. When a setting is true, show the value being checked as color instead of the image.
// Group them into one value so adding a view does not add more arguments to fill_triangle and draw_mesh.
struct DebugView {
    bool uv;  // UV を色にして塗る（u が赤、v が緑。#11） / Draw UVs as color (u is red, v is green; #11).
    // ニアの面で切った三角形に、色をつけて塗る（#12。draw_mesh だけが使う）
    // Color and fill the triangle clipped by the near plane (#12; only draw_mesh uses this).
    bool clipped;  
    bool normal_length;  // 混ぜた法線の長さを、白黒にして塗る（#13） / Show the length of the blended normal as grayscale (#13).
    bool mip_level;  // ミップレベル（どの段を使ったか）を色にして塗る（#15） / Color the mip level used (#15).
};

// 画面の上に置いた頂点。w で割ったあとの位置と、混ぜるのに要る 1 / w、UV、法線、世界の中の位置を持つ
// A vertex placed on screen. It stores its position after dividing by w, 1 / w for interpolation, UV, normal, and world position.
struct ScreenVertex {
    // x, y は画面のピクセルの位置。z は w で割ったあとの深度（0 が手前、1 が奥）
    // x and y are screen pixel positions. z is depth after dividing by w (0 is near, 1 is far).
    Vec3 position;  
    // 1 / w。w は、割る前の4つ目の値で、カメラからの奥行きと同じ
    // The value after dividing by w. Before division, w is the fourth component and is the same as camera depth.
    float inv_w;  
    Vec2 uv;  // x が u、y が v / x is u, and y is v.
    // 世界の中での法線（長さ1）。ピクセルごとに混ぜて、光の計算に使う
    // Normal in world space (unit length). Blend it per pixel and use it for lighting.
    Vec3 normal;  
    // 世界の中の位置。ツヤの計算で、ピクセルから目へ向かう向きを求めるのに使う
    // Position in world space. Used to find the direction from the pixel to the eye for the specular calculation.
    Vec3 world_pos;  
};

// 三角形 a, b, c の上で、画面の位置 p に来る UV を返す
// UV を、そのまま混ぜると、斜めの面で歪む。画面の上でまっすぐ（一次式で）変わるのは、w で割った値
// だから、u / w、v / w、1 / w を混ぜて、最後に w で割り戻す（透視補正。#11）
// p が三角形の外にあっても、式はそのまま使える。三角形の面を、外へ延ばした先の UV が返る。隣のピクセルの UV を求めるのに使う
// Return the UV at screen position p on triangle a, b, c.
// Interpolating UVs directly distorts them on slanted surfaces. Values divided by w vary linearly on screen.
// So interpolate u / w, v / w, and 1 / w, then divide by w at the end (perspective correction, #11).
// The same formula works even outside the triangle. It returns the UV on the extended triangle plane and is used to find neighboring pixels’ UVs.
Vec2 interpolate_uv(const ScreenVertex& a, const ScreenVertex& b, const ScreenVertex& c, Vec2 p) {
    const Vec2 a_xy = to_vec2(a.position);
    const Vec2 b_xy = to_vec2(b.position);
    const Vec2 c_xy = to_vec2(c.position);

    // 重心座標。fill_triangle と同じ式で求める
    // Barycentric coordinates, computed with the same formula as fill_triangle.
    const float area = edge_function(a_xy, b_xy, c_xy);
    const float b0 = edge_function(b_xy, c_xy, p) / area;
    const float b1 = edge_function(c_xy, a_xy, p) / area;
    const float b2 = edge_function(a_xy, b_xy, p) / area;

    // u / w、v / w、1 / w を混ぜて、割り戻す
    // Interpolate u / w, v / w, and 1 / w, then divide back.
    const float inv_w = b0 * a.inv_w + b1 * b.inv_w + b2 * c.inv_w;
    const float u_over_w = b0 * (a.uv.x * a.inv_w) + b1 * (b.uv.x * b.inv_w) + b2 * (c.uv.x * c.inv_w);
    const float v_over_w = b0 * (a.uv.y * a.inv_w) + b1 * (b.uv.y * b.inv_w) + b2 * (c.uv.y * c.inv_w);
    const float w = 1.0f / inv_w;
    return Vec2{u_over_w * w, v_over_w * w};
}

// a, b, c を頂点とする三角形の中を、画像で塗る
// 頂点は、画面の上の位置（ピクセル）と深度、1 / w、UV、法線、世界の中の位置を持つ
// 頂点は、画面の上で時計回りに並べる。反時計回りだと面積がマイナスになり、何も塗られない
// mips は、貼る画像を、段ごとに並べた配列（ミップマップ）。mips[0] が元の画像で、段の番号が増えるほど、半分ずつ小さい画像になる
// 画像の色は、ミップマップの、段の番号（小数）の前後の2つの段から、バイリニアで取って混ぜる（トライリニア）。遠くほど、小さい段の画像を使う
// 光は、ピクセルごとに計算する。混ぜた法線で、拡散（ランバート）を求めて画像の色に掛け、ツヤ（スペキュラ）を白で足す
// to_light は、面から光へ向かう向き（長さ1）。camera_pos は、目の位置。ambient は、光が当たらない面にも足す明るさ（0〜1）。1 にすると、光の向きに関係なく、画像の色そのままで塗れる
// specular は、ツヤの強さ（0〜1）。0 なら、ツヤを足さない
// debug_view は、確かめ用の表示の切り替え。uv が true なら、画像の代わりに UV を色にして塗る。normal_length が true なら、混ぜた法線の長さを白黒にして塗る
// mip_level が true なら、画像の代わりに、使った段の番号を色にして塗る
// depth_buffer は、ピクセルごとに、今までに塗ったものの中で一番手前の深度を覚えておく表。canvas.pixels と同じ並びで、(x, y) は depth_buffer[y * canvas.width + x]
// Rasterize the triangle with vertices a, b, and c into the image.
// Each vertex stores its screen position (in pixels), depth, 1 / w, UV, normal, and world position.
// Order vertices clockwise on screen. Counterclockwise triangles have negative area and are not drawn.
// mips is an array of texture images, one for each mip level. mips[0] is the original image; each higher level is half the size of the previous one.
// Blend colors from the two mip levels around the fractional mip level (trilinear filtering). Use smaller mip levels farther away.
// Calculate lighting per pixel. Use the interpolated normal to calculate diffuse (Lambert) lighting, multiply by the texture color, then add the specular highlight in white.
// to_light points from the surface toward the light (unit length). camera_pos is the eye position. ambient is the brightness added even to surfaces without direct light (0 to 1). At 1, the texture color is drawn as-is regardless of light direction.
// specular is the highlight strength (0 to 1). 0 adds no highlights.
// debug_view selects debug views. If uv is true, draw UVs as colors instead of the texture. If normal_length is true, show the length of the interpolated normal as grayscale.
// If mip_level is true, show the used mip level as color instead of the image.
// depth_buffer stores the nearest depth drawn so far for each pixel. It has the same layout as canvas.pixels; (x, y) is at depth_buffer[y * canvas.width + x].
void fill_triangle(Canvas& canvas, std::vector<float>& depth_buffer, const ScreenVertex& a, const ScreenVertex& b, const ScreenVertex& c, const std::vector<Texture>& mips, Vec3 to_light, Vec3 camera_pos, float ambient, float specular, const DebugView& debug_view) {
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

    // 頂点ごとに、法線・世界の中の位置を w で割っておく（1 / w を掛ける）。これも、三角形ごとに1回決めれば足りる
    // UV は、interpolate_uv の中で割る
    // For each vertex, multiply the normal and world position by 1 / w. This needs to be done only once per triangle.
    // interpolate_uv divides UV inside the function.
    const Vec3 a_normal_over_w = a.normal * a.inv_w;
    const Vec3 b_normal_over_w = b.normal * b.inv_w;
    const Vec3 c_normal_over_w = c.normal * c.inv_w;
    const Vec3 a_world_over_w = a.world_pos * a.inv_w;
    const Vec3 b_world_over_w = b.world_pos * b.inv_w;
    const Vec3 c_world_over_w = c.world_pos * c.inv_w;

    // ツヤの鋭さ。大きいほど、ツヤが小さく鋭くなる。64 は、つるつるの玉の感じ
    // Specular sharpness. A higher value makes the highlight smaller and sharper. 64 gives a polished ball look.
    const float shininess = 64.0f;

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

                    // UV も、同じ割合で混ぜる。透視補正は、interpolate_uv の中でしている
                    // Interpolate UVs by the same amount. Perspective correction is done inside interpolate_uv.
                    const Vec2 uv = interpolate_uv(a, b, c, p);

                    // 法線と、世界の中の位置も、同じ割合で混ぜる。UV と同じ理由で、w で割った値を混ぜて、最後に w で戻す
                    // Interpolate the normal and world position with the same weights. As with UVs, interpolate values divided by w, then divide by w at the end.
                    const float inv_w = b0 * a.inv_w + b1 * b.inv_w + b2 * c.inv_w;
                    const Vec3 normal_over_w = a_normal_over_w * b0 + b_normal_over_w * b1 + c_normal_over_w * b2;
                    const Vec3 world_over_w = a_world_over_w * b0 + b_world_over_w * b1 + c_world_over_w * b2;

                    // 割り戻す。割り算は遅いので、w を1回だけ求めて、法線・位置には掛け算で戻す
                    // Undo the division. Division is slow, so calculate w once and multiply the normal and position by it to restore them.
                    const float w = 1.0f / inv_w;
                    const Vec3 mixed_normal = normal_over_w * w;
                    const Vec3 world_pos = world_over_w * w;

                    // ミップレベル（使う段の番号）を求める。隣のピクセルへ1つ進むと、画像の上で何テクセル進むか、で決まる
                    // 1テクセルなら0段目（元の画像）、2テクセルなら1段目、4テクセルなら2段目……。2倍ごとに1段なので、log2 で数える
                    // 段が1つしかない画像（1色の画像）は、縮める必要がないので、調べない
                    // Find the mip level to use. It depends on how many texels in the image you move when stepping one pixel to a neighbor.
                    // One texel means level 0 (the source image), two texels means level 1, four means level 2, and so on. Each doubling adds one level, so use log2.
                    // An image with only one level (a solid-color image) does not need to be reduced, so skip this check.
                    float level = 0.0f;
                    const int max_level = static_cast<int>(mips.size()) - 1;
                    if (max_level > 0) {
                        // 右と下のピクセルの UV。同じ三角形の式で、位置を1ピクセルずらして求める。三角形の外にはみ出してもよい
                        // UVs at the pixel to the right and below. Use the same triangle formula, offsetting the position by one pixel. They may lie outside the triangle.
                        const Vec2 uv_right = interpolate_uv(a, b, c, Vec2{p.x + 1.0f, p.y});
                        const Vec2 uv_down = interpolate_uv(a, b, c, Vec2{p.x, p.y + 1.0f});

                        // UV の差は、画像の幅を 1 としたときの長さ。幅と高さを掛けて、テクセルの数にする
                        // The UV difference is measured relative to an image width of 1. Multiply by the width and height to get the number of texels.
                        const float du_dx = (uv_right.x - uv.x) * static_cast<float>(mips[0].width);
                        const float dv_dx = (uv_right.y - uv.y) * static_cast<float>(mips[0].height);
                        const float du_dy = (uv_down.x - uv.x) * static_cast<float>(mips[0].width);
                        const float dv_dy = (uv_down.y - uv.y) * static_cast<float>(mips[0].height);

                        // 右へ1ピクセル、下へ1ピクセル進んだときの、画像の上の長さ（テクセル）
                        // Image-space distance in texels when moving one pixel right and one pixel down.
                        const float step_x = std::sqrt(du_dx * du_dx + dv_dx * dv_dx);
                        const float step_y = std::sqrt(du_dy * du_dy + dv_dy * dv_dy);

                        // 長いほうに合わせる。短いほうに合わせると、長い向きでは、テクセルを飛ばして読むことになり、ちらつく
                        // Match the longer dimension. Matching the shorter one would skip texels along the longer direction and cause flicker.
                        level = std::log2(std::max(step_x, step_y));

                        // 拡大しているとき（1ピクセルが1テクセルより小さい）は、log2 がマイナスになる。0段目より大きい画像はないので、0 にする
                        // std::clamp ではなく max を先に書くのは、NaN（数でないもの）が来ても 0 になるようにするため
                        // When magnifying (one pixel covers less than one texel), log2 is negative. There is no mip level above level 0, so clamp it to 0.
                        // Write max before std::clamp so the result is 0 even if the input is NaN (not a number).
                        level = std::min(std::max(0.0f, level), static_cast<float>(max_level));
                    }

                    Color color = {};
                    if (debug_view.uv) {
                        color = uv_to_color(uv.x, uv.y);
                    } else if (debug_view.normal_length) {
                        color = length_to_color(length(mixed_normal));
                    } else if (debug_view.mip_level) {
                        // 使った段の番号を、色にして塗る。小数の段の番号は、いちばん近い段（混ぜる割合が大きいほう）にする
                        // Color the mip level used. For a fractional level, choose the nearest level (the one with the larger blend weight).
                        color = mip_level_to_color(static_cast<int>(std::round(level)));
                    } else {
                        // 向きの違う、長さ1の法線を混ぜると、長さが1より短くなる。光の計算は、長さが1の前提なので、混ぜたあとに長さを1に戻す
                        // Blending unit normals with different directions makes their length less than 1. Lighting assumes unit length, so normalize the result after blending.
                        const Vec3 normal = normalize(mixed_normal);

                        // ランバートの式（#10）を、ピクセルごとに計算する。画像の色に、明るさを掛ける
                        // Calculate Lambert’s equation (#10) per pixel. Multiply the image color by the brightness.
                        const float diffuse = std::max(0.0f, dot(normal, to_light));
                        const float light = ambient + (1.0f - ambient) * diffuse;
                        color = scale_color(sample_trilinear(mips, uv.x, uv.y, level), light);

                        // ツヤ（ブリン・フォン）。光へ向かう向きと、目へ向かう向きの、ちょうど真ん中の向き（ハーフベクトル）が、法線とそろうほど強く光る
                        // 内積を shininess 回掛けると（累乗）、そろったところだけが鋭く光る。マイナスの内積は、累乗する前に 0 にする
                        // Specular highlight (Blinn-Phong). The closer the halfway direction between the light and eye directions (the half vector) is to the normal, the brighter the highlight.
                        // Raise the dot product to shininess to make the highlight sharp only where the directions line up. Set negative dot products to 0 before raising them to a power.
                        if (specular > 0.0f) {
                            const Vec3 to_eye = normalize(camera_pos - world_pos);
                            const Vec3 halfway = normalize(to_light + to_eye);
                            const float shine = specular * std::pow(std::max(0.0f, dot(normal, halfway)), shininess);
                            color = add_white(color, shine);
                        }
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

// 大きさを、x 方向に x 倍、y 方向に y 倍、z 方向に z 倍にする行列。方向ごとに倍率を変えると、形が伸びたり縮んだりする
// A matrix that scales by x in the x direction, y in the y direction, and z in the z direction. Different scale values stretch or shrink the shape.
Mat4 scale(float x, float y, float z) {
    Mat4 r = identity();
    r.m[0][0] = x;
    r.m[1][1] = y;
    r.m[2][2] = z;
    return r;
}

// 行と列を入れ替えた行列
// A matrix with its rows and columns swapped.
Mat4 transpose(const Mat4& a) {
    Mat4 r = {};
    for (int row = 0; row < 4; row++) {
        for (int col = 0; col < 4; col++) {
            r.m[col][row] = a.m[row][col];
        }
    }
    return r;
}

// 逆行列。a の動きを、元に戻す行列（a * inverse(a) は、何も動かさない行列になる）
// 中身は、今はわからなくていい。ここでは、「transpose と組み合わせて、法線を変換するのに使う」ことだけ覚えておく
// 掛け算の表を、1列ずつ単位行列に変えていく方法（掃き出し法）で求めている
// 逆に戻せない行列（0 倍につぶす動きなど）は、何もしない行列を返す
// Inverse matrix. It reverses the transformation of a (a * inverse(a) becomes the identity matrix).
// You do not need to understand the details yet. For now, remember that we combine it with transpose to transform normals.
// We calculate it by changing the matrix into the identity matrix one column at a time (Gauss-Jordan elimination).
// If a matrix cannot be inverted (for example, a transform that scales by 0), return the identity matrix.
Mat4 inverse(const Mat4& a) {
    Mat4 left = a;
    Mat4 right = identity();
    for (int col = 0; col < 4; col++) {
        // この列で一番大きい数の行を、先頭に持ってくる。0 に近い数で割って、誤差が大きくなるのを避けるため
        // Move the row with the largest value in this column to the top. This avoids dividing by a value close to 0 and increasing error.
        int pivot = col;
        for (int row = col + 1; row < 4; row++) {
            if (std::abs(left.m[row][col]) > std::abs(left.m[pivot][col])) {
                pivot = row;
            }
        }
        if (left.m[pivot][col] == 0.0f) {
            return identity();
        }
        for (int k = 0; k < 4; k++) {
            std::swap(left.m[col][k], left.m[pivot][k]);
            std::swap(right.m[col][k], right.m[pivot][k]);
        }

        // 先頭の数が 1 になるように割って、ほかの行のこの列を 0 にする
        // Divide so the first value becomes 1, then make the values in this column 0 in the other rows.
        const float inv_pivot = 1.0f / left.m[col][col];
        for (int k = 0; k < 4; k++) {
            left.m[col][k] *= inv_pivot;
            right.m[col][k] *= inv_pivot;
        }
        for (int row = 0; row < 4; row++) {
            if (row != col) {
                const float factor = left.m[row][col];
                for (int k = 0; k < 4; k++) {
                    left.m[row][k] -= factor * left.m[col][k];
                    right.m[row][k] -= factor * right.m[col][k];
                }
            }
        }
    }
    return right;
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

// 頂点。透視投影まで掛け終わった位置（w で割る前）と、UV、法線、世界の中の位置を持つ
// w で割る前の形で持つのは、割ると、w が消えてしまうため。UV や法線の透視補正に、割る前の w が要る
// Vertex with UV, normal, world position, and position after perspective projection, before dividing by w.
// Keep the position before dividing by w, because division removes w. The original w is needed for perspective-correct interpolation of UVs and normals.
struct Vertex {
    Vec4 position;
    Vec2 uv;  // x が u、y が v / x is u, and y is v.
    Vec3 normal;  // 世界の中での法線（長さ1） / Normal in world space (unit length).
    Vec3 world_pos;  // 世界の中の位置。透視投影を掛ける前の位置 / Position in world space, before applying perspective projection.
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

    // 割る前の w は、UV や法線を混ぜるときに要る。1 / w にして、頂点に持たせておく
    // The pre-division w is needed to interpolate UVs and normals. Store 1 / w on each vertex.
    return ScreenVertex{Vec3{sx, sy, depth}, 1.0f / clip.w, vertex.uv, vertex.normal, vertex.world_pos};
}

// 頂点が、ニアの面より後ろ（カメラの側）にあるか。ニアの面は、カメラの少し前に置いた、見えない面
// 透視投影を掛けたあとの z は、ニアの面の上で 0、ファーで 1 になる。だから、z が 0 より小さければ、ニアの面よりカメラの側にある
// Check whether a vertex is behind the near plane (on the camera side). The near plane is an invisible plane just in front of the camera.
// After projection, z is 0 on the near plane and 1 on the far plane. So if z is less than 0, the vertex is on the camera side of the near plane.
bool is_behind(const Vertex& vertex) {
    return vertex.position.z < 0.0f;
}

// 2つの頂点の間を、割合 t（0 で a、1 で b）で混ぜる。位置も UV も法線も世界の中の位置も、同じ割合で混ぜる
// w で割る前の位置と UV は、辺の上を、同じ割合で変わっていく。だから、同じ t で混ぜれば、辺の上の1点になる
// 混ぜた法線の長さは 1 より短くなるが、ピクセルごとに混ぜたあとで長さを 1 に戻すので、ここでは戻さない
// Interpolate between two vertices using t (0 gives a, 1 gives b). Interpolate the position, UV, normal, and world position by the same amount.
// Before the perspective divide, position and UV change linearly along the edge. Interpolating them with the same t therefore gives a point on the edge.
// The interpolated normal is shorter than 1, but it will be normalized after interpolation per pixel, so do not normalize it here.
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
        a.normal + (b.normal - a.normal) * t,
        a.world_pos + (b.world_pos - a.world_pos) * t,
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

// 三角形の集まり。頂点ごとの値の並びと、三角形の番号の並びを、別々に持つ
// 1つの頂点を、いくつもの三角形が使い回すため。同じ頂点の位置を、何度も書かずに済む（床や板は使い回す。OBJ から読んだモデルは、load_obj が角ごとに頂点を作るので、使い回さない）
// A collection of triangles. Store the per-vertex values and the triangle indices in separate arrays.
// Vertices are shared by several triangles, so their positions need not be stored repeatedly. The floor and boards share vertices. Models loaded from OBJ do not, because load_obj creates a vertex for each corner.
struct Mesh {
    std::vector<Vec3> positions;  // 頂点の位置 / Vertex position.
    // 頂点ごとの UV。positions と同じ数。UV を持たないモデル（ティーポット）は、空のまま
    // UV for each vertex, with the same count as positions. Models without UVs (the teapot) leave this empty.
    std::vector<Vec2> uvs;  
    // 頂点ごとの法線（長さ1）。positions と同じ数。法線を持たないモデル（ティーポット、床、板）は、空のまま
    // Unit normal for each vertex, with the same count as positions. Models without normals (the teapot, floor, and boards) leave this empty.
    std::vector<Vec3> normals;  
    // 3つで1つの三角形。positions の何番目の頂点を使うかの番号（0 から数える）
    // One triangle made from three vertex indices into positions (counting from 0).
    std::vector<int> indices;  
};

// OBJ の f の行の、角1つ分。位置・UV・法線の番号を持つ。OBJ の番号は 1 から始まる。ないものは 0
// One corner in an OBJ f line. It stores the position, UV, and normal indices. OBJ indices start at 1; 0 means the value is missing.
struct Corner {
    int position;
    int uv;
    int normal;
};

// "5"、"5/2"、"5//7"、"5/2/7" のどれかの形の文字を、Corner にする。読めたら true
// 左から順に、位置・UV・法線の番号。UV や法線がないモデルは、後ろが省かれる。UV だけがない形は、真ん中が空になる
// Parse a string in one of the forms "5", "5/2", "5//7", or "5/2/7" into a Corner. Return true if parsing succeeds.
// The numbers are the position, UV, and normal indices, from left to right. Models without UVs or normals omit the trailing parts. If only the UV is missing, the middle part is empty.
bool parse_corner(const std::string& text, Corner& corner) {
    // "/" で区切って、3つの文字に分ける。足りない分は、空の文字になる
    // Split the string at "/" into three parts. Missing parts become empty strings.
    std::string parts[3];
    std::istringstream in(text);
    for (int i = 0; i < 3; i++) {
        std::getline(in, parts[i], '/');
    }

    // 空の文字は 0 になる。数字でない文字も 0 になるので、位置が 0 以下なら、読めなかったことにする
    // An empty string converts to 0. Non-numeric text also converts to 0, so treat positions at or below 0 as invalid.
    corner.position = std::atoi(parts[0].c_str());
    corner.uv = std::atoi(parts[1].c_str());
    corner.normal = std::atoi(parts[2].c_str());
    return corner.position > 0 && corner.uv >= 0 && corner.normal >= 0;
}

// OBJ ファイルを読んで、mesh に入れる。読めたら true
// OBJ は文字で書かれたファイル。ここで使うのは、頂点の位置 "v x y z"、UV "vt u v"、法線 "vn x y z" と、三角形の行 "f a/b/c ..."（角が3つ）
// ほかの行（# で始まるコメントなど）は読み飛ばす
// Read an OBJ file into mesh. Return true if it was read successfully.
// OBJ files are text files. This loader reads vertex positions ("v x y z"), UVs ("vt u v"), normals ("vn x y z"), and triangle faces ("f a/b/c ...", with three corners).
// Skip other lines, including comments that start with #.
bool load_obj(const char* path, Mesh& mesh) {
    std::ifstream file(path);
    if (!file) {
        std::printf("cannot open: %s\n", path);
        std::printf("run it from Visual Studio (F5), or set the working directory to the folder that has the model file\n");
        return false;
    }

    // OBJ の v、vt、vn の番号は、別々に数える。f の行の "5/2/7" は、5 番目の位置と、2 番目の UV と、7 番目の法線を、組にするという意味
    // だから、ファイルの中身は、いったん別々の配列に読む。f の角1つごとに、それぞれから1つずつ選んで、そろった頂点を mesh に作る
    // 同じ組が何度も出ても、まとめない。頂点は増えるが、読み方が単純になる
    // OBJ position (v), UV (vt), and normal (vn) indices are counted separately. In an f line, "5/2/7" means to combine position 5, UV 2, and normal 7.
    // So first read each type into a separate array. For each corner in an f line, select one value from each array and create a complete vertex in mesh.
    // Do not merge repeated combinations. This creates more vertices, but keeps the loader simple.
    std::vector<Vec3> positions;
    std::vector<Vec2> uvs;
    std::vector<Vec3> normals;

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
            positions.push_back(p);
        } else if (head == "vt") {
            Vec2 uv = {};
            in >> uv.x >> uv.y;
            if (in.fail()) {
                skipped_lines++;
                continue;
            }

            // OBJ の v は、画像の下が 0、上が 1。この回までの UV は、画像の上が 0。だから、1 から引いて向きをそろえる
            // In OBJ files, v is 0 at the bottom of the image and 1 at the top. UVs in this episode use 0 at the top, so subtract from 1 to flip the direction.
            uvs.push_back(Vec2{uv.x, 1.0f - uv.y});
        } else if (head == "vn") {
            Vec3 n = {};
            in >> n.x >> n.y >> n.z;
            if (in.fail()) {
                skipped_lines++;
                continue;
            }
            normals.push_back(n);
        } else if (head == "f") {
            std::string text[3];
            in >> text[0] >> text[1] >> text[2];

            // 角を3つ読めなかった行と、4つ目がある行（四角形など）は、この読み方では扱えない
            // 壊れた三角形を作らないように、数だけ数えて飛ばす
            // Skip lines that do not contain exactly three corners, including quads and other polygons. Count them so malformed triangles are not created.
            std::string extra;
            if (in.fail() || (in >> extra)) {
                skipped_lines++;
                continue;
            }

            // 3つの角を読む。番号は、読んだ数の範囲の中に収まっているか調べる
            // ファイルは外から来るものなので、壊れているかもしれない。範囲の外を読むと、プログラムが壊れるため
            // Read three corners. Check that each index is within the number of values read.
            // Files come from outside the program and may be invalid. Reading past the end would break the program.
            Corner corners[3] = {};
            bool is_valid = true;
            for (int k = 0; k < 3; k++) {
                is_valid = is_valid && parse_corner(text[k], corners[k]);
                is_valid = is_valid && corners[k].position <= static_cast<int>(positions.size());
                is_valid = is_valid && corners[k].uv <= static_cast<int>(uvs.size());
                is_valid = is_valid && corners[k].normal <= static_cast<int>(normals.size());
            }
            if (!is_valid) {
                skipped_lines++;
                continue;
            }

            // 角1つごとに、新しい頂点を作る。番号は、頂点を作った順
            // Create a new vertex for each corner. Number vertices in the order they are created.
            for (int k = 0; k < 3; k++) {
                // OBJ の番号は 1 から始まる。配列の番号は 0 から
                // OBJ indices start at 1. Array indices start at 0.
                mesh.positions.push_back(positions[corners[k].position - 1]);
                if (corners[k].uv > 0) {
                    mesh.uvs.push_back(uvs[corners[k].uv - 1]);
                }
                if (corners[k].normal > 0) {
                    mesh.normals.push_back(normals[corners[k].normal - 1]);
                }
                mesh.indices.push_back(static_cast<int>(mesh.positions.size()) - 1);
            }
        }
    }

    if (skipped_lines > 0) {
        std::printf("skipped lines: %d (only v, vt, vn and f with 3 corners are supported)\n", skipped_lines);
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
    std::printf("uvs: %d\n", static_cast<int>(mesh.uvs.size()));
    std::printf("normals: %d\n", static_cast<int>(mesh.normals.size()));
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
            const float t = static_cast<float>(j) / static_cast<float>(cells_y);  // 下が 0、上が 1 / Bottom is 0, top is 1.
            mesh.positions.push_back(Vec3{-half_width + 2.0f * half_width * s, height * t, 0.0f});
            // 画像は上の行が v = 0
            // The top row of the image is v = 0.
            mesh.uvs.push_back(Vec2{repeat_u * s, repeat_v * (1.0f - t)});  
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

// mesh の三角形を、1つずつ塗る。裏を向いた三角形は、塗らずに捨てる
// model は、メッシュを世界の中に置く行列（自分の動き）。view_projection は、世界を画面に映す行列（カメラのビュー行列と、透視投影）
// mips は、三角形に貼る画像を、段ごとに並べた配列（ミップマップ）。mesh が UV を持たないときは、全部の頂点の UV を (0, 0) にする。だから、1色の画像（make_solid_texture）を、1段だけ入れて渡すと、その色で塗れる
// to_light は、面から光へ向かう向き（長さ1）。camera_pos は、目の位置。光は、塗るときにピクセルごとに計算する（fill_triangle）
// specular は、ツヤの強さ（0〜1）。ツヤは、描くものごとに変える。床や壁は 0 で、ツヤなし
// debug_view は、確かめ用の表示の切り替え。clipped が true なら、ニアの面で切った三角形を、色をつけて塗る（切ってできた三角形が、どこにあるかを見るための表示）
// ほかの表示（UV、法線の長さ）は、fill_triangle に渡す
// Draw each triangle in mesh. Skip triangles that face away.
// model transforms the mesh into the world (the object transform). view_projection transforms the world onto the screen (the camera view and perspective projection).
// mips is an array of texture images, one per mip level. If mesh has no UVs, set every vertex UV to (0, 0). Passing one mip level from make_solid_texture therefore draws the mesh in that color.
// to_light points from the surface toward the light (unit length). camera_pos is the eye position. Calculate lighting per pixel while drawing (fill_triangle).
// specular is the highlight strength (0 to 1). Set it per object; the floor and walls use 0, with no highlights.
// debug_view selects debug views. If clipped is true, draw triangles clipped at the near plane in color so their positions can be seen.
// Pass other views (UV and normal length) to fill_triangle.
void draw_mesh(Canvas& canvas, std::vector<float>& depth_buffer, const Mesh& mesh, const Mat4& model, const Mat4& view_projection, const std::vector<Texture>& mips, Vec3 to_light, Vec3 camera_pos, float specular, const DebugView& debug_view) {
    const int vertex_count = static_cast<int>(mesh.positions.size());

    // UV と法線は、頂点と同じ数だけあるときだけ、使う
    // Use UVs and normals only when their counts match the vertex count.
    const bool has_uv = static_cast<int>(mesh.uvs.size()) == vertex_count;
    const bool has_normal = static_cast<int>(mesh.normals.size()) == vertex_count;

    // 法線専用の行列。モデルの動きと同じ行列で変換すると、縦横で倍率の違う拡大をしたときに、法線が面に垂直でなくなる
    // 逆行列の転置を使うと、どんな動きでも、法線は面に垂直なまま
    // A matrix just for normals. Transforming a normal with the same matrix as the model can make it stop being perpendicular to the surface when the model is scaled differently in each direction.
    // Using the transpose of the inverse keeps the normal perpendicular under any transformation.
    const Mat4 normal_matrix = transpose(inverse(model));

    // 頂点を先に全部、世界の中の位置と、透視投影まで掛け終わった頂点（w で割る前）にする。1つの頂点は何枚もの三角形が使うので、1回ずつ計算すれば足りる
    // w で割るのは、三角形を切ったあと。割ってしまうと、カメラの後ろの点が、画面の反対側へ飛んでしまうため
    // 法線は、世界の中の向きに直しておく。光も世界の座標で決めているので、そろえるため。法線を持たないメッシュは、ここでは仮に (0, 0, 0) にして、三角形ごとに面の法線を入れる
    // First transform every vertex to world position and projected position (before dividing by w). A vertex can be used by many triangles, so calculate it only once.
    // Divide by w after clipping triangles. If we divide earlier, points behind the camera fly to the opposite side of the screen.
    // Transform normals to world directions to match the light, which is also defined in world space. For meshes without normals, use (0, 0, 0) for now and set the face normal for each triangle.
    std::vector<Vertex> vertices;
    vertices.reserve(mesh.positions.size());
    for (int i = 0; i < vertex_count; i++) {
        const Vec3 p = mesh.positions[i];
        const Vec4 placed = model * Vec4{p.x, p.y, p.z, 1.0f};

        Vec3 normal = Vec3{0.0f, 0.0f, 0.0f};
        if (has_normal) {
            // 法線は向きなので、移動はしない。4つ目の数を 0 にして掛けると、移動の分が足されない
            // A normal is a direction, so it does not move. Multiplying with 0 as the fourth component prevents translation from being added.
            const Vec3 n = mesh.normals[i];
            const Vec4 moved = normal_matrix * Vec4{n.x, n.y, n.z, 0.0f};

            // 拡大すると長さが変わる。長さが1の前提なので、1に戻す
            // Scaling changes the length. Normalize it because the next step assumes unit length.
            normal = normalize(Vec3{moved.x, moved.y, moved.z});
        }
        vertices.push_back(Vertex{view_projection * placed, has_uv ? mesh.uvs[i] : Vec2{0.0f, 0.0f}, normal, Vec3{placed.x, placed.y, placed.z}});
    }

    // 切ってできた三角形に塗る色。四角形を2つに分けたときの、1つ目と2つ目で色を変えて、2つあることが見えるようにする
    // Fill colors for triangles created by splitting a quad. Use different colors for the first and second triangles so both are visible.
    const std::vector<Texture> clipped_first = {make_solid_texture(from_hex(0xFF8000))};
    const std::vector<Texture> clipped_second = {make_solid_texture(from_hex(0x00C0FF))};

    // 光が当たらない面も真っ黒にならないよう、全体に少しだけ明るさを足す（環境光）
    // 足した分を 1 から引いておくと、一番明るい面でも、明るさは 1 を超えない
    // Add a little light everywhere (ambient light) so surfaces away from the light are not completely black.
    // Subtract the added amount from 1 so even the brightest surface does not exceed brightness 1.
    const float ambient = 0.2f;

    // 1つの三角形を切った結果を入れる場所。3つで1つの三角形。三角形ごとに空にして使い回す
    // Storage for the result of clipping one triangle. Three vertices make one triangle. Clear and reuse it for each triangle.
    std::vector<Vertex> pieces;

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

        Vertex va = vertices[ia];
        Vertex vb = vertices[ib];
        Vertex vc = vertices[ic];

        // 法線を持たないメッシュは、面の法線を、3つの頂点に持たせる。3つとも同じ向きなので、ピクセルごとに混ぜても、面全体が同じ向きのまま（#10 の、面ごとの陰影になる）
        // 面の法線は、世界の中の位置から求める。光の向きも世界の座標で決めているので、そろえるため。切っても、三角形の向きは変わらないので、切る前に1回求めれば足りる
        // For a mesh without normals, give each vertex the face normal. All three point the same way, so interpolating per pixel keeps the whole face flat (the flat shading from #10).
        // Find the face normal from positions in world space. Lighting directions are also in world space, so they must match. Clipping does not change the triangle’s direction, so calculate it once before clipping.
        if (!has_normal) {
            const Vec3 normal = face_normal(va.world_pos, vb.world_pos, vc.world_pos);
            va.normal = normal;
            vb.normal = normal;
            vc.normal = normal;
        }

        // ニアの面で切る。カメラの前にある三角形は、切られずに、そのまま1つ出てくる
        // Clip against the near plane. A triangle in front of the camera passes through unchanged as one triangle.
        const bool is_clipped = is_behind(va) || is_behind(vb) || is_behind(vc);
        pieces.clear();
        clip_near(va, vb, vc, pieces);

        // 切ってできた三角形を、1つずつ塗る。ここで初めて、w で割って画面の位置にする
        // Fill each triangle created by clipping. This is where we first divide by w to get screen coordinates.
        const int piece_count = static_cast<int>(pieces.size() / 3);
        for (int k = 0; k < piece_count; k++) {
            const ScreenVertex a = to_screen(canvas, pieces[k * 3]);
            const ScreenVertex b = to_screen(canvas, pieces[k * 3 + 1]);
            const ScreenVertex c = to_screen(canvas, pieces[k * 3 + 2]);

            // 画面の上で反時計回りなら、裏を向いている。塗る前に、ここで捨てる（背面カリング）
            // If a triangle is counterclockwise on screen, it faces backward. Skip it here before filling (back-face culling).
            if (edge_function(to_vec2(a.position), to_vec2(b.position), to_vec2(c.position)) <= 0.0f) {
                continue;
            }

            if (debug_view.clipped && is_clipped) {
                // 色をつけた三角形は、光の計算で色が変わらないよう、環境光を 1 にして、ツヤは 0 にする。ほかの表示は、全部 false
                // For colored triangles, set ambient light to 1 and specular to 0 so lighting does not change their color. Set all other debug views to false.
                fill_triangle(canvas, depth_buffer, a, b, c, (k == 0) ? clipped_first : clipped_second, to_light, camera_pos, 1.0f, 0.0f, DebugView{});
            } else {
                fill_triangle(canvas, depth_buffer, a, b, c, mips, to_light, camera_pos, ambient, specular, debug_view);
            }
        }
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
    // sphere.obj は、半径1の球。位置・UV・法線を持つ。sphere_fine.obj は、同じ球を、三角形をもっと細かくしたもの。読み込む名前を変えて比べられる
    // Load the model and image. Search for files in the working directory (the project folder when you press F5 in Visual Studio).
    // Print model vertex counts and image width and height in the console.
    // sphere.obj is a unit sphere with positions, UVs, and normals. sphere_fine.obj is the same sphere with more triangles. Change the filename to compare them.
    Mesh sphere_mesh;
    const bool is_sphere_loaded = load_obj("sphere.obj", sphere_mesh);
    Texture brick;
    const bool is_brick_loaded = load_bmp("brick.bmp", brick);
    Texture doodle;
    const bool is_doodle_loaded = load_bmp("doodle.bmp", doodle);
    Texture wall;
    const bool is_wall_loaded = load_bmp("wall.bmp", wall);

    // 1つでも読めなかったときは、背景を赤くして知らせる。理由は、コンソールに出ている
    // If any file fails to load, show a red background. The console explains why.
    const bool is_loaded = is_sphere_loaded && is_brick_loaded && is_doodle_loaded && is_wall_loaded;
    const Color background = is_loaded ? from_hex(0x101030) : from_hex(0x801818);

    // 球は、1色の画像（レイトレーサー編 #04 の球と同じずんだ色）を貼って、床や板と同じ描き方で描く
    // Apply a solid-color texture (the same zunda green as the sphere in Raytracer #04) and draw the sphere like the floor and boards.
    const Texture sphere_texture = make_solid_texture(from_hex(0xA6E68C));

    // 2×2 の白黒のチェッカー画像。バイリニアの混ざり方が、画像の真ん中に来ているかを、確かめるときに使う
    // A 2x2 black-and-white checkerboard image. Use it to check whether bilinear blending lands at the center of the image.
    const Texture checker = make_checker_texture(from_hex(0xFFFFFF), from_hex(0x000000));

    // 画像は、段ごとに並べた配列（ミップマップ）にして渡す。mips[0] が元の画像（0段目）で、半分ずつ縮めた画像が続く
    // 1色の画像（球と卵）は、最初から 1×1 なので、段は1つだけになる
    // Pass the image as an array of mip levels (a mipmap). mips[0] is the source image (level 0), followed by images reduced by half.
    // A solid-color image (the sphere and egg) is already 1 × 1, so it has only one level.
    const std::vector<Texture> brick_mips = make_mipmaps(brick);
    const std::vector<Texture> wall_mips = make_mipmaps(wall);
    const std::vector<Texture> doodle_mips = make_mipmaps(doodle);
    const std::vector<Texture> sphere_mips = make_mipmaps(sphere_texture);

    // 白と黒の横縞の画像（16 × 16。1行ごとに入れ替わる）。小ネタで、レンガの代わりに床に貼る
    // A black-and-white striped image (16 × 16, alternating each row). A small joke: use it on the floor instead of the brick texture.
    const std::vector<Texture> stripe_mips = make_mipmaps(make_stripe_texture(from_hex(0xFFFFFF), from_hex(0x000000), 16));

    // 部屋：横も奥行きも 16 の正方形で、真ん中が原点。高さは 4。天井はない（上を向くと、背景の夜空が見える）
    // 床：レンガの画像1枚（128 × 64）が、世界の 4 × 2 の広さ。だから UV は、右へ 0〜4、奥へ 0〜8
    // 壁：板を4枚。しっくいの画像1枚（64 × 64）が、世界の 2 × 2 の広さ。だから UV は、右へ 0〜8、下へ 0〜2
    // 床と壁は、タイルに分けて作る。1つのタイルは、四角形（三角形2つ）。床は 6 × 6 個（1つが約 2.7 四方）、壁は横に 6 個、縦に 2 個
    // 大きな三角形2つで作ると、カメラが部屋の中にいるとき、1つの三角形が、カメラの前から後ろまでまたがってしまう
    // ポスター：看板の絵（82 × 62）の縦横の比に、ほぼ合わせた板。壁に貼る。分けない
    // Room: a 16-by-16 square centered at the origin, 4 units high, with no ceiling (the night sky is visible when looking up).
    // Floor: one 128 x 64 brick image covers 4 x 2 world units, so UVs run 0 to 4 across and 0 to 8 into the room.
    // Walls: four boards. One 64 x 64 plaster image covers 2 x 2 world units, so UVs run 0 to 8 across and 0 to 2 down.
    // Tile the floor and walls with quads (two triangles each): 6 x 6 floor tiles (about 2.7 units square), and 6 across by 2 high on each wall.
    // With only two large triangles, one triangle would span from in front of the camera to behind it while the camera is inside the room.
    // Poster: an undivided board attached to a wall, with an aspect ratio close to the sign picture (82 x 62).
    const float room_half = 8.0f;
    const float wall_height = 4.0f;
    const int tile_count = 6;
    const Mesh floor_mesh = make_floor(room_half, room_half, 4.0f, 8.0f, tile_count, tile_count);
    const Mesh wall_mesh = make_board(room_half, wall_height, 8.0f, 2.0f, tile_count, 2);
    const Mesh poster_mesh = make_board(1.2f, 1.8f, 1.0f, 1.0f, 1, 1);

    // 面から光へ向かう向き。+X が右、+Y が上、-Z が手前
    // 部屋の隅（カメラの最初の位置）から見て、左手前の上に太陽がある。そうすると、最初に見える正面の壁と右の壁が明るくなる
    // 背中側の壁は、光が当たらず、環境光だけの暗い色になる。壁ごとに明るさが違うと、どちらを向いているかが分かる
    // Direction from the face toward the light. +X is right, +Y is up, and -Z is toward the camera.
    // From the room corner where the camera starts, the sun is above and to the left-front, so the front and right walls seen first are lit.
    // The wall behind the camera gets no direct light and stays dark under ambient light alone. Different brightness makes each wall's orientation clear.
    const Vec3 to_light = normalize(Vec3{-0.5f, 0.8f, -0.6f});

    // 透視投影の行列。画面に映る範囲を決める。毎フレーム変わらないので、ループの外で1回だけ作る
    // 縦の視野角は 50 度。ニアは 0.1、ファーは 100。#07 から、この値を使っている
    // ニアの面より手前は映らない。0.1 は、壁にぴったり近づいても、画面が切れすぎない近さ
    // Perspective projection matrix. It sets the visible range and does not change each frame, so create it once outside the loop. Vertical field of view: 50 degrees; near plane: 0.1; far plane: 100 (used since #07). Nothing closer than the near plane is shown. At 0.1, the view is not cut off too much even right against a wall.
    const float aspect = static_cast<float>(canvas.width) / static_cast<float>(canvas.height);
    const Mat4 projection = perspective(to_radians(50.0f), aspect, 0.1f, 100.0f);

    // カメラ。部屋の隅に立って、球と卵のほうを向いて始める。目の高さは 1.6
    // Start in a corner of the room, facing the sphere and egg. Eye height is 1.6.
    Camera camera = {Vec3{-5.0f, 1.6f, -6.0f}, to_radians(40.0f), 0.0f};

    // 歩く速さ（1秒あたりに進む距離）。世界の 1 を 1 メートルと考えると、小走りくらい
    // Walking speed in units per second. If one world unit is 1 meter, this is about a light jog.
    const float walk_speed = 3.0f;

    // 見回す速さ。マウスは、画面の上で1ピクセル動いたときに回る角度（ラジアン）。矢印キーは、1秒あたりに回る角度（ラジアン）
    // Look speed. For the mouse, this is the angle (in radians) for each pixel of movement on screen. For the arrow keys, it is the angle (in radians) per second.
    const float mouse_sensitivity = 0.003f;
    const float key_turn_speed = 1.0f;

    // 上下に見回せる限り。真上や真下（90 度）まで向くと、ヨーの向きが決まらなくなる。その少し手前で止める
    // The vertical look limit. Looking straight up or down (90 degrees) makes yaw undefined, so stop just before that.
    const float max_pitch = to_radians(89.0f);

    // 光の当たり方。ツヤの強さは、描くものごとに決める（draw_mesh の specular）。床や壁は 0 で、ツヤなし。球と卵は 1 で、光が目に入るところは真っ白になる
    // Lighting. Set specular strength per object (draw_mesh’s specular). The floor and walls use 0 (no specular); the sphere and egg use 1 and shine white where the light reaches the eye.
    const float no_specular = 0.0f;
    const float glossy = 1.0f;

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

    // true にすると、3D の代わりに、2×2 のチェッカー画像を、画面いっぱいに引き伸ばして映す。テクセルとテクセルの間の混ざり方を、大きく見るための表示
    // If true, show the 2x2 checkerboard image stretched across the screen instead of the 3D scene. This view magnifies the blending between texels.
    const bool show_checker = false;

    // true にすると、3D の代わりに、看板の絵を、画面の高さいっぱいに引き伸ばして映す（看板のような大きさ）。画像のふちの混ざり方を見るための表示
    // If true, show the sign picture stretched to the full screen height instead of the 3D scene, like a sign. This view shows blending at the image edges.
    const bool show_sign = false;

    // true にすると、3D の代わりに、レンガと看板の絵の、全部の段（半分ずつ縮めた画像）を並べて映す。ミップマップが正しく作れたかを、目で確かめるための表示
    // If true, show every mip level of the brick and sign picture images in place of the 3D scene. Each level is half the size of the previous one. This view checks whether mipmaps were created correctly.
    const bool show_mips = false;

    // true にすると、床の画像を、レンガから白黒の横縞に替える。遠くの床の明るさを見るための表示（小ネタ）
    // If true, replace the floor texture with black-and-white horizontal stripes. This view shows the floor brightness in the distance (bonus).
    const bool show_stripe_floor = false;

    // 卵が回る速さ（1秒あたりのラジアン）。0 にすると止まる
    // Egg rotation speed in radians per second. Set it to 0 to stop.
    const float egg_spin_speed = 0.5f;

    while (canvas.update()) {
        // Esc キーで終わる
        // Press Esc to exit.
        if (canvas.is_key_down(key_escape)) {
            break;
        }

        // 起動してからの秒数。卵の角度に使う
        // Seconds since startup, used for the egg’s angle.
        const float time = canvas.time;

        // 1フレームの時間。#05 と同じく、動く量にこれを掛けて、PC の速さに関係なく同じ速さで動かす
        // 窓を動かしたときなどに、時間が長く止まることがある。止まったあとに一気に飛ばないよう、0.1 秒で止める
        // Time for one frame. As in #05, multiply movement by this so it stays at the same speed regardless of PC speed. Long pauses can happen when moving the window; cap the time at 0.1 seconds so movement does not jump afterward.
        const float dt = std::min(canvas.delta_time, 0.1f);

        // マウスで見回す。左ボタンを押している間だけ（ドラッグ）。押していないときは、窓を閉じようとして動かしても、視点が回らない
        // マウスを右へ動かす（dx がプラス）と、ヨーが増えて、右を向く
        // マウスを下へ動かす（dy がプラス）と、ピッチが増えて、下を向く。画面の y は下向きなので、そのまま足してよい
        // Look around with the mouse, only while holding the left button (dragging). If the button is not held, moving the window to close it will not rotate the view.
        // Moving the mouse right (positive dx) increases yaw and turns right.
        // Moving it down (positive dy) increases pitch and looks down. Screen y points down, so we can add it as is.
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
        // ヨーが 0 のとき、前は +Z（奥）、右は +X。ヨーが増えて右を向くと、前は +X のほうへ、右は -Z のほうへ回る
        // Build the walking direction from yaw only. Do not use pitch, so looking up while walking does not send the character into the sky.
        // At yaw 0, forward is +Z (away) and right is +X. As yaw increases and turns right, forward turns toward +X and right turns toward -Z.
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

        // 確かめ用の表示の切り替えを、1つにまとめる。画像の代わりに、確かめたいものを色にして映す
        // Group all debug-view settings into one value. Show the value being checked instead of the image.
        DebugView debug_view = {};
        debug_view.uv = show_uv;

        // C キーを押している間だけ、ニアの面で切った三角形に色をつける
        // Color the triangles clipped by the near plane only while the C key is held.
        debug_view.clipped = canvas.is_key_down('C');

        // N キーを押している間だけ、混ぜた法線の長さを白黒で映す。1 なら白、短いほど暗い。法線の長さが正しいかを、目で確かめるための表示
        // While N is held, show the length of the interpolated normal in grayscale. 1 is white; shorter lengths are darker. This view checks whether normal lengths are correct.
        debug_view.normal_length = canvas.is_key_down('N');

        // M キーを押している間だけ、ミップレベルを色で映す。0段目が赤、1段目が黄、2段目が緑、3段目が水色……。どの段を使っているかを、目で確かめるための表示
        // While M is held, show the mip level as a color: level 0 is red, level 1 yellow, level 2 green, level 3 cyan, and so on. This view lets you see which level is used.
        debug_view.mip_level = canvas.is_key_down('M');

        // カメラが動くので、毎フレーム、ビュー行列を作り直す。世界を画面に映す行列は、モデルの動きを掛ける前のもの
        // 法線と光は、この行列を掛ける前の「世界の座標」で計算する
        // The camera moves, so rebuild the view matrix every frame. The matrix that maps the world to the screen is made before applying the model's motion.
        // Calculate normals and light in "world space," before applying this matrix.
        const Mat4 view_projection = projection * make_view(camera);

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

        if (show_mips) {
            // 3D の代わりに、全部の段を並べて映す。上の行にレンガ、下の行に看板の絵
            // Show every mip level in place of the 3D scene. Bricks are in the top row and the sign picture is in the bottom row.
            draw_mipmaps(canvas, brick_mips, 4, 4);
            draw_mipmaps(canvas, doodle_mips, 4, 76);
        } else if (show_checker) {
            // 3D の代わりに、チェッカー画像を、画面いっぱいに映す。画面の縦横の比に合わせて引き伸ばすので、テクセルは横長の四角になる
            // Show the checkerboard image across the screen instead of the 3D scene. Stretch it to match the screen aspect ratio, so texels become wide rectangles.
            draw_texture_stretched(canvas, checker, 0, 0, canvas.width, canvas.height);
        } else if (show_sign && is_doodle_loaded) {
            // 看板の絵は、縦横の比を保ったまま、高さを画面の高さに合わせる。横は、画面の真ん中に置く
            // Scale the sign picture to match the screen height while keeping its aspect ratio. Center it horizontally.
            const int sign_height = canvas.height;
            const int sign_width = sign_height * doodle.width / doodle.height;
            draw_texture_stretched(canvas, doodle, (canvas.width - sign_width) / 2, 0, sign_width, sign_height);
        } else if (show_texture) {
            // 3D の代わりに、読み込んだ画像を、左上に2枚並べる
            // Show two copies of the loaded image at the top left instead of the 3D scene.
            draw_texture(canvas, brick, 4, 4);
            draw_texture(canvas, doodle, brick.width + 8, 4);
        } else if (is_loaded) {
            // 読み込めたときだけ描く。画像が空だと、色を取れない
            // 板は、手前（-Z）を向いている。4枚の壁は、板を、部屋の内側を向くように回して、四方に置く
            // 右の壁（x = 8）は内側（-X）を向くので、y 軸のまわりに 90 度。左の壁は -90 度。手前の壁は 180 度
            // ポスターは、奥の壁（z = 8）の少し手前に置く。壁と同じ深さに置くと、どちらが手前か決まらなくなる
            // 球と卵は、どちらも sphere.obj（半径1の球）を、部屋の中に浮かべたもの。カメラの最初の位置から、球は左に、卵は右に見える
            // 球は、1.1 倍に大きくするだけ
            // 卵は、球を縦に2倍に伸ばしたもの（横 0.7、縦 1.4）。動きは、右から順に、縦横で倍率を変えて伸ばす、斜めに傾ける、y 軸のまわりに回す、部屋の中の場所へ動かす
            // 傾けてから回すと、卵の先が円を描いて回って、ツヤが動く。立てたまま回すと、どの向きから見ても同じ形なので、ツヤが動かない
            // Draw only if the image loaded; an empty image has no color to sample.
            // The board faces forward (-Z). Rotate four copies to face inward and place them around the room.
            // The right wall (x = 8) faces inward (-X), so rotate 90 degrees around Y; rotate the left wall by -90 degrees and the front wall by 180 degrees.
            // Place the poster just in front of the back wall (z = 8). At the same depth, it would be unclear which surface is in front.
            // Both the sphere and egg are sphere.obj (a unit-radius sphere) floating in the room. From the camera’s starting position, the sphere appears on the left and the egg on the right.
            // The sphere is simply scaled up by 1.1.
            // The egg is a sphere stretched to twice its height (0.7 wide, 1.4 tall). From right to left in the transform, scale it differently on each axis, tilt it diagonally, rotate around Y, then move it into the room.
            // Tilting before rotation makes the egg’s tip trace a circle and moves the highlight. Rotating it upright keeps the same shape from every direction, so the highlight does not move.
            const Mat4 far_wall_model = translate(0.0f, 0.0f, room_half);
            const Mat4 near_wall_model = translate(0.0f, 0.0f, -room_half) * rotate_y(to_radians(180.0f));
            const Mat4 right_wall_model = translate(room_half, 0.0f, 0.0f) * rotate_y(to_radians(90.0f));
            const Mat4 left_wall_model = translate(-room_half, 0.0f, 0.0f) * rotate_y(to_radians(-90.0f));
            const Mat4 poster_model = translate(-3.0f, 1.2f, room_half - 0.02f);
            const Mat4 sphere_model = translate(-3.1f, 1.2f, -2.1f) * scale(1.1f);
            const Mat4 egg_model = translate(-0.5f, 1.9f, -3.0f) * rotate_y(time * egg_spin_speed) * rotate_x(to_radians(40.0f)) * scale(0.7f, 1.4f, 0.7f);

            const std::vector<Texture>& floor_mips = show_stripe_floor ? stripe_mips : brick_mips;
            draw_mesh(canvas, depth_buffer, floor_mesh, identity(), view_projection, floor_mips, to_light, camera.position, no_specular, debug_view);
            draw_mesh(canvas, depth_buffer, wall_mesh, far_wall_model, view_projection, wall_mips, to_light, camera.position, no_specular, debug_view);
            draw_mesh(canvas, depth_buffer, wall_mesh, near_wall_model, view_projection, wall_mips, to_light, camera.position, no_specular, debug_view);
            draw_mesh(canvas, depth_buffer, wall_mesh, right_wall_model, view_projection, wall_mips, to_light, camera.position, no_specular, debug_view);
            draw_mesh(canvas, depth_buffer, wall_mesh, left_wall_model, view_projection, wall_mips, to_light, camera.position, no_specular, debug_view);
            draw_mesh(canvas, depth_buffer, poster_mesh, poster_model, view_projection, doodle_mips, to_light, camera.position, no_specular, debug_view);
            draw_mesh(canvas, depth_buffer, sphere_mesh, sphere_model, view_projection, sphere_mips, to_light, camera.position, glossy, debug_view);
            draw_mesh(canvas, depth_buffer, sphere_mesh, egg_model, view_projection, sphere_mips, to_light, camera.position, glossy, debug_view);
        }

        if (show_depth) {
            draw_depth_buffer(canvas, depth_buffer);
        }

        canvas.present();
    }
}
