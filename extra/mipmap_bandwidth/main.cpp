// 番外編「ミップマップは帯域も減らす」の実験用プログラム
// ラスタライザー編 #15 の完成形（トライリニアのミップマップ）を土台にして、長く続く床を描く。床には、コードで描いた大きなレンガのテクスチャを貼る
// テクスチャを読むたびに、「メモリのどの箱から読んだか」を数える。実験用に足した仕組みで、本編には入れない
//
// 計算する場所（CPU や GPU）と、データが置いてある場所（メモリ）は離れている。メモリからは、1テクセルずつではなく、64 バイトの箱でまとめて運ぶ
// 運んだ箱は、手元の小さな棚（キャッシュ）にしばらく置いておける。棚にあれば、メモリまで取りに行かなくてよい。棚になかった回数が、メモリから運んだ箱の数になる
// この実験の棚は、32 KB（箱 512 個）。8 個ずつの組に分かれていて、いっぱいのときは、一番古く使った箱から捨てる。ピクセルを 1 つ塗るたびに読む4つ（トライリニアなら8つ）のテクセルを、全部数える
// 数えるのは、1フレームの最初から。前のフレームの棚は、持ち越さない（毎回、空の棚から始める）
//
// 操作
//   1 2 3   … テクスチャの大きさを 256 / 1024 / 4096 にする（256 × 256、1024 × 1024、4096 × 4096）
//   4       … ミップなし（#14 のバイリニア。いちばん大きい画像だけを読む）
//   5       … ミップあり（#15 のトライリニア）
//   6       … 左右に並べる（左：ミップなし、右：ミップあり）。最初はこれ。左右とも、画面全体を描いたときの数字
//   R       … 棚になかったテクセルを読んだピクセルを、赤く塗る
//   C       … 数える処理の入り切り。数えるのは重いので、切ると速くなる（速さだけ比べたいとき）
//   K       … 棚の大きさを切り替える（32 KB → 128 KB → 512 KB → 8 KB → 32 KB → ……）
//   T       … 6つの組み合わせ（大きさ 3 つ × ミップなし・あり）を、決まったカメラで数えて、表をコンソールに出す
//   I       … 今の数字を、コンソールに出す
//   W A S D … 歩く。マウスの左ボタンのドラッグか、矢印キーで見回す（#12 と同じ）
//   0       … 最初の位置に戻る
//   Esc     … 終わる
// 画面の左上（左右に並べたときは、左と右の上）の数字。字は高さ 5 ピクセルの自作の文字
//   MIP / NO MIP … ミップあり・なし
//   TEX          … テクスチャの大きさ
//   CACHE        … 棚の大きさ
//   MOVED        … 1フレームで、メモリから運んだ量（棚になかった回数 × 64 バイト）
//   HIT          … テクセルを読んだ回数のうち、棚にあった割合
//   RED          … 色を取ったピクセルのうち、棚になかったテクセルを1つでも読んだピクセルの割合（R で赤く塗られるピクセル）
//   MS           … 絵を作る部分の時間（ミリ秒。最近のフレームの平均。数えている間は、数える時間も入っている）
// 左右に並べたとき、画面の下の棒は、運んだ量（長いほうが 140 ピクセル）。画面の下の小さな四角の印は、今の状態（明るいのが選ばれている）
//   左から順に、1 2 3、4 5 6、R、C
//
// 重いので、Release で動かすのがおすすめ。Visual Studio のツールバーの「Debug」を「Release」に切り替えて、F5 を押す
// Debug でも動くが、4096 × 4096 の画像を作るのに数秒かかり、数えながら描くのは Release の 5 倍ほど遅い（この実験のためのプログラムなので、速さは Release で見る）
// 画像はファイルを使わず、起動したときにコードで描く。起動したときに、画像を作る時間とメモリの量をコンソールに出す
// 数えるのは、CPU の本物のキャッシュとは別の、このプログラムの中の模擬の棚。数えても、絵は変わらない（赤く塗る R を除く）
// Experimental program for the extra episode “Mipmaps Save Bandwidth, Too.”
// It builds on the finished Rasterizer #15 (trilinear mipmaps) and draws a long floor with a large brick texture generated in code.
// Each texture read counts which memory block it accesses. This mechanism is for the experiment and is not part of the main series.
//
// The processor (CPU or GPU) is separate from memory. Data is transferred in 64-byte blocks, not one texel at a time.
// A fetched block can stay in a small nearby cache. If it is there, memory need not be accessed again. The number of cache misses is the number of blocks fetched from memory.
// This experiment uses a 32 KB cache (512 blocks), split into sets of eight. When full, it evicts the least recently used block. Count every texel read for each pixel (four for bilinear, eight for trilinear).
// Counting starts at the beginning of each frame. Do not keep the previous frame’s cache; start with an empty cache each time.
//
// Controls
// 1/2/3: Set texture size to 256, 1024, or 4096 (256×256, 1024×1024, or 4096×4096).
// 4: No mipmaps (bilinear sampling as in #14; read only the largest image).
// 5: Use mipmaps (trilinear sampling as in #15).
// 6: Show both side by side (no mipmaps on the left, mipmaps on the right). This is the default; both counters cover the full screen.
// R: Color pixels red if they read at least one texel that missed the cache.
// C: Toggle counting. Counting is expensive, so turning it off makes rendering faster when comparing speed.
// K: Change cache size (32 KB → 128 KB → 512 KB → 8 KB → 32 KB → …).
// T: Count all six combinations (three sizes × with/without mipmaps) from a fixed camera and print a table.
// I: Print the current numbers to the console.
// W/A/S/D: Walk; look around by dragging the left mouse button or using the arrow keys, as in #12.
// 0: Return to the starting position.
// Esc: Exit.
// The upper-left overlay (on both sides in split view) uses custom 5-pixel-high text.
// MIP / NO MIP: whether mipmaps are used.
// TEX: texture size.
// CACHE: cache size.
// MOVED: data transferred from memory in one frame (cache misses × 64 bytes).
// HIT: share of texel reads that hit the cache.
// RED: share of shaded pixels that read at least one texel that missed the cache; these are colored red with R.
// MS: image creation time in milliseconds (recent frame average; includes counting time while counting).
// In split view, the bottom bars show transferred data (longer bar is 140 pixels). The small indicators at bottom show active settings, from left to right: 1, 2, 3, 4, 5, 6, R, C.
//
// Use a Release build because this is slow. Change “Debug” to “Release” in Visual Studio’s toolbar and press F5.
// It also runs in Debug, but creating the 4096 × 4096 image takes a few seconds, and rendering while counting is about five times slower than Release. Use Release to compare speed.
// The image is generated in code at startup; no image file is used. Print its creation time and memory use to the console.
// The counted cache is a simulation inside this program, separate from the CPU’s real cache. Counting does not change the image, except for the red overlay (R).

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <numbers>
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

// 色を s 倍にする。1 より小さければ暗く、大きければ明るくなる。255 を超えないように止める
// Scale a color by s. Values below 1 darken it; values above 1 brighten it. Clamp to 255.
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

// 色 a と色 b の間を、割合 t（0 で a、1 で b）で混ぜる。#15 と同じ
// Blend colors a and b by amount t (0 gives a, 1 gives b), as in #15.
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

// 1テクセルの大きさ。メモリの中では、赤・緑・青・もう1つ（透明度）の4バイトで持つものとして数える
// このプログラムの Color は3バイトだが、GPU のテクスチャは、4バイトずつそろえて持つのがふつう。住所を求めるときは、4バイトとして計算する
// Size of one texel. Count it as four bytes in memory: red, green, blue, and one more byte for alpha.
// This program's Color uses three bytes, but GPU textures are usually stored in groups of four bytes. Calculate addresses as if each texel used four bytes.
const int bytes_per_texel = 4;

// メモリから運ぶ箱の大きさ（バイト）。4バイトのテクセルなら、横に並んだ 16 個が1つの箱に入る
// Size of a memory transfer block in bytes. With 4-byte texels, one block holds 16 texels in a row.
const int box_bytes = 64;

// 手元の棚（キャッシュ）。箱を何個か置いておける。置き場所は、箱の番号で決まる
// 棚は、「組」に分かれている。箱の番号を組の数で割った余りが、その箱を置ける組。1つの組には、ways 個まで置ける
// 組がいっぱいのときに新しい箱を置くなら、その組の中で、一番古く使った箱を捨てる
// Cache. It can hold several blocks, each assigned to a slot by its block index.
// The cache is divided into sets. A block goes into the set given by its index modulo the number of sets. Each set holds up to ways blocks.
// When a set is full and a new block is added, discard the least recently used block in that set.
struct Cache {
    int set_count;  // 組の数 / Number of sets.
    int way_count;  // 1つの組に置ける箱の数 / Number of chunks in one set.
    // 置いてある箱の番号。set_count × way_count 個。組 s の箱は、boxes[s * way_count] から way_count 個。空いているところは -1
    // Numbers of the stored blocks. There are set_count × way_count entries. Set s uses way_count entries starting at boxes[s * way_count]. Empty slots are -1.
    std::vector<int> boxes;  
    // その箱を最後に使った番号（read_box を呼んだ何回目か）。大きいほど新しい。空いているところは 0
    // The last-use index for this line (the number of calls to read_box). Larger values are newer. Empty slots are 0.
    std::vector<int> last_used;  
    int clock;  // read_box を呼んだ回数。last_used に書く番号 / Number of calls to read_box. Store the index in last_used.
    long long hit_count;  // 棚にあった回数 / Cache hits.
    // 棚になかった回数。メモリから運んだ箱の数と同じ
    // Cache misses. This equals the number of blocks transferred from memory.
    long long miss_count;  
    long long pixel_count;  // 色を取ったピクセルの数 / Number of pixels sampled.
    // そのうち、棚になかったテクセルを1つでも読んだピクセルの数（赤く塗られるピクセル）
    // Number of pixels that read at least one texel that was not in the cache (the pixels drawn in red).
    long long missed_pixel_count;  
};

// size_kb（KB）の棚を作る。箱の数は、size_kb × 1024 ÷ 64。それを way_count 個ずつの組に分ける
// Create a cache with size_kb kilobytes. It holds size_kb * 1024 / 64 lines, divided into sets of way_count lines.
Cache make_cache(int size_kb, int way_count) {
    Cache cache = {};
    cache.way_count = way_count;
    cache.set_count = std::max(size_kb * 1024 / box_bytes / way_count, 1);
    cache.boxes.assign(cache.set_count * way_count, -1);
    cache.last_used.assign(cache.set_count * way_count, 0);
    return cache;
}

// 棚を空にして、数も 0 に戻す。1フレームごとに、空の棚から始めるため
// Clear the cache and reset the counts to 0 so each frame starts with an empty cache.
void clear_cache(Cache& cache) {
    std::fill(cache.boxes.begin(), cache.boxes.end(), -1);
    std::fill(cache.last_used.begin(), cache.last_used.end(), 0);
    cache.clock = 0;
    cache.hit_count = 0;
    cache.miss_count = 0;
    cache.pixel_count = 0;
    cache.missed_pixel_count = 0;
}

// 番号 box の箱を読む。棚にあれば true（当たり）。なければ false（外れ。メモリまで取りに行く）にして、棚に置く
// 置くときは、その組の中の一番古い箱（空きがあれば空き）と入れ替える
// Look up box number box. Return true on a cache hit; otherwise return false (a miss, which requires fetching from memory) and store it in the cache.
// On insertion, replace the oldest box in its set, or use an empty slot if available.
bool read_box(Cache& cache, int box) {
    const int first = (box % cache.set_count) * cache.way_count;
    cache.clock++;

    int oldest = first;
    for (int way = 0; way < cache.way_count; way++) {
        const int i = first + way;
        if (cache.boxes[i] == box) {
            cache.last_used[i] = cache.clock;
            cache.hit_count++;
            return true;
        }
        if (cache.last_used[i] < cache.last_used[oldest]) {
            oldest = i;
        }
    }

    cache.boxes[oldest] = box;
    cache.last_used[oldest] = cache.clock;
    cache.miss_count++;
    return false;
}

// 貼るための画像（テクスチャ）。1マスを、画面のピクセルと区別して「テクセル」と呼ぶ
// texels は、上の行から順に、左から右へ並ぶ。(x, y) は texels[y * width + x]。y が 0 の行が、画像の一番上
// start は、この画像（ミップマップの1つの段）が、メモリの中のどこから始まるか。テクセル何個目か、で数える
// The texture image to sample. Call one image cell a texel to distinguish it from a screen pixel.
// texels are stored row by row, from left to right. Coordinate (x, y) is texels[y * width + x], with y = 0 at the top row.
// start is the first texel of this image (one mip level) in memory.
struct Texture {
    int width = 0;
    int height = 0;
    int start = 0;
    std::vector<Color> texels;
};

// 画像の (x, y) 番のテクセルの色を返す。番号が画像の外にはみ出していたら、反対側へ回して読む（繰り返し。#11 と同じ）
// % は、マイナスの数に使うと、マイナスの余りを返す（-1 % 128 は -1）。だから、幅（高さ）を足してから、もう一度 % する
// cache が nullptr でなければ、このテクセルが入っている箱を、棚から読む。数えるのは、テクセルを読むここだけ
// Return the color of texel (x, y). If the index is outside the image, wrap around to the other side (same as #11).
// When used with a negative number, % returns a negative remainder (-1 % 128 is -1). Add the width or height, then use % again.
// If cache is not nullptr, read the cache line containing this texel. Count reads only here, where texels are accessed.
Color texel(const Texture& texture, int x, int y, Cache* cache) {
    const int wrapped_x = (x % texture.width + texture.width) % texture.width;
    const int wrapped_y = (y % texture.height + texture.height) % texture.height;

    if (cache != nullptr) {
        // メモリの中の住所（テクセル何個目か）。この段の始まりに、上の行の分と、左の列の分を足す
        // 4バイトずつなので、バイトの住所は 4 倍。それを 64 で割ると、何番目の箱に入っているかが分かる
        // Memory address (texel index). Add the row offset and the column offset to this level’s start.
        // Each texel is 4 bytes, so multiply by 4 for the byte address. Divide by 64 to find its cache line.
        const int address = texture.start + wrapped_y * texture.width + wrapped_x;
        read_box(*cache, address * bytes_per_texel / box_bytes);
    }
    return texture.texels[wrapped_y * texture.width + wrapped_x];
}

// バイリニア：UV の位置のまわりにある4つのテクセルを、近さに応じて混ぜて返す（#14 と同じ）
// 4つのテクセルは、どれも texel を通して読むので、数えるときは4回読んだことになる
// Bilinear filtering: blend the four texels around the UV position according to their distance (same as #14).
// Each texel is read through texel, so count 4 reads per pixel.
Color sample_bilinear(const Texture& texture, float u, float v, Cache* cache) {
    // 繰り返し（ラップ）：整数の部分を引いて、小数部分だけを使う
    // Wrap the coordinates: remove the integer part and keep the fractional part.
    const float wrapped_u = u - std::floor(u);
    const float wrapped_v = v - std::floor(v);

    // テクセルの中心どうしの間を混ぜる。だから、0.5 を引いて、「0 番の中心が 0、1 番の中心が 1」になる位置にそろえる
    // Interpolate between texel centers. Subtract 0.5 so the centers of texels 0 and 1 are at positions 0 and 1.
    const float x = wrapped_u * static_cast<float>(texture.width) - 0.5f;
    const float y = wrapped_v * static_cast<float>(texture.height) - 0.5f;

    // 左上のテクセルの番号（ix, iy）と、そこから右（下）へ、どれだけ進んでいるか（fx, fy。0〜1）
    // Top-left texel index (ix, iy) and fraction toward the next texel to the right (fx) and below (fy), from 0 to 1.
    const float x0 = std::floor(x);
    const float y0 = std::floor(y);
    const float fx = x - x0;
    const float fy = y - y0;
    const int ix = static_cast<int>(x0);
    const int iy = static_cast<int>(y0);

    // 上の2つを横に混ぜ、下の2つを横に混ぜる。できた2つを、縦に混ぜる
    // Blend the top two horizontally and the bottom two horizontally, then blend those results vertically.
    const Color top = mix_color(texel(texture, ix, iy, cache), texel(texture, ix + 1, iy, cache), fx);
    const Color bottom = mix_color(texel(texture, ix, iy + 1, cache), texel(texture, ix + 1, iy + 1, cache), fx);
    return mix_color(top, bottom, fy);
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

// 画像を、半分の大きさにして返す。2×2 のテクセルを1つにまとめて、4つの色の平均にする（#15 と同じ）
// Return an image at half size. Combine each 2×2 texel block into one texel by averaging its four colors (same as #15).
Texture make_half_texture(const Texture& src) {
    Texture half;
    half.width = std::max(src.width / 2, 1);
    half.height = std::max(src.height / 2, 1);
    half.texels.assign(half.width * half.height, Color{0, 0, 0});
    for (int y = 0; y < half.height; y++) {
        for (int x = 0; x < half.width; x++) {
            // 画像を作るときは、数えない
            // Do not count while creating the image.
            const Color a = texel(src, x * 2, y * 2, nullptr);
            const Color b = texel(src, x * 2 + 1, y * 2, nullptr);
            const Color c = texel(src, x * 2, y * 2 + 1, nullptr);
            const Color d = texel(src, x * 2 + 1, y * 2 + 1, nullptr);
            half.texels[y * half.width + x] = average_color(a, b, c, d);
        }
    }
    return half;
}

// ミップマップを作る。元の画像から、半分ずつ縮めた画像を、1×1 になるまで作って、段ごとに並べた配列にして返す（#15 と同じ）
// 段は、メモリの中で、0段目のすぐ後ろに、1段目、2段目……と続けて置く。段ごとの start は、前の段の start に、前の段のテクセルの数を足したもの
// Build a mipmap by repeatedly halving the source image until it is 1 × 1. Return the levels in an array (same as #15).
// Store levels contiguously in memory: level 0, then level 1, level 2, and so on. Each level starts after the previous level’s texel count.
std::vector<Texture> make_mipmaps(const Texture& base) {
    std::vector<Texture> mips;
    mips.push_back(base);
    mips.back().start = 0;
    while (mips.back().width > 1 || mips.back().height > 1) {
        Texture half = make_half_texture(mips.back());
        half.start = mips.back().start + mips.back().width * mips.back().height;
        mips.push_back(half);
    }
    return mips;
}

// トライリニア：段の番号 level（小数）の前後の2つの段から、バイリニアで色を取って、level の小数部分の割合で混ぜる（#15 と同じ）
// 2つの段を読むので、数えるときは、1ピクセルで8回読んだことになる
// Trilinear filtering: sample the two mip levels around the fractional level, using bilinear filtering, then blend by the fractional part of level (same as #15).
// It reads two levels, so count 8 reads per pixel.
Color sample_trilinear(const std::vector<Texture>& mips, float u, float v, float level, Cache* cache) {
    const int max_level = static_cast<int>(mips.size()) - 1;
    const int level0 = static_cast<int>(std::floor(level));
    // 一番小さい段では、次の段がないので、同じ段を2回読む
    // At the smallest level, there is no next level, so read the same level twice.
    const int level1 = std::min(level0 + 1, max_level);  
    const float t = level - static_cast<float>(level0);
    return mix_color(sample_bilinear(mips[level0], u, v, cache), sample_bilinear(mips[level1], u, v, cache), t);
}

// 整数 x, y, seed から、0 以上 1 未満の小数を作る。同じ入力なら、いつも同じ答えが返る
// 乱数の代わり。実行のたびに絵が変わらないように、ばらばらに見えるだけの決まった計算にしている
// Make a value from 0 up to but not including 1 from integers x, y, and seed. The same inputs always give the same result.
// This replaces random numbers. The calculation only looks random, so the image stays the same each run.
float hash_to_float(int x, int y, int seed) {
    uint32_t h = static_cast<uint32_t>(x) * 374761393u + static_cast<uint32_t>(y) * 668265263u + static_cast<uint32_t>(seed) * 2147483647u;
    h = (h ^ (h >> 13)) * 1274126177u;
    h = h ^ (h >> 16);
    return static_cast<float>(h & 0xFFFFFFu) / 16777216.0f;
}

// レンガの模様の画像を、size × size で作る。ファイルは使わず、コードで描く（自作）。size は 64 の倍数にする
// 横に 4 個、縦に 8 段のレンガを並べる。1段ごとに、レンガの半分だけ横にずらす。目地（レンガのあいだのすき間）の太さは、size の 1/64
// size が大きくなっても、レンガの数と形は同じ。変わるのは、細かさだけ。テクセルごとの粒（明るさのばらつき）が細かくなり、拡大すると細かく見える
// 左右・上下の端が、反対側の端とつながる。床に繰り返して貼っても、つなぎ目が出ない
// Create a brick pattern image at size × size in code, without using a file (procedural). Use a size that is a multiple of 64.
// Arrange 4 bricks across and 8 rows. Shift each row by half a brick. The mortar gap is size / 64.
// The number and shape of bricks stay the same as size grows; only the detail changes. Texel noise becomes finer and looks finer when enlarged.
// Make opposite edges meet so the texture repeats on the floor without seams.
Texture make_brick_texture(int size) {
    const int rows = 8;
    const int bricks_per_row = 4;
    const int row_height = size / rows;
    const int brick_width = size / bricks_per_row;
    const int mortar = std::max(size / 64, 1);

    Texture texture;
    texture.width = size;
    texture.height = size;
    texture.texels.assign(size * size, Color{0, 0, 0});
    for (int y = 0; y < size; y++) {
        const int row = y / row_height;
        const int y_in_brick = y % row_height;
        const int shift = (row % 2 == 1) ? brick_width / 2 : 0;
        for (int x = 0; x < size; x++) {
            const int shifted_x = x + shift;
            const int brick = (shifted_x / brick_width) % bricks_per_row;
            const int x_in_brick = shifted_x % brick_width;

            // レンガごとに、色合いを少しずつ変える。目地は、暗い灰色
            // Vary each brick’s color slightly. Use dark gray for the mortar.
            Color base = from_hex(0x6A6A70);
            if (y_in_brick >= mortar && x_in_brick >= mortar) {
                const float tone = 0.86f + 0.24f * hash_to_float(brick, row, 1);
                const float tone_r = tone * (0.97f + 0.06f * hash_to_float(brick, row, 2));
                const float tone_g = tone;
                const float tone_b = tone * (0.97f + 0.06f * hash_to_float(brick, row, 3));
                const Color sand = from_hex(0xC4A882);
                base = Color{
                    static_cast<uint8_t>(std::min(static_cast<float>(sand.r) * tone_r, 255.0f)),
                    static_cast<uint8_t>(std::min(static_cast<float>(sand.g) * tone_g, 255.0f)),
                    static_cast<uint8_t>(std::min(static_cast<float>(sand.b) * tone_b, 255.0f)),
                };
            }

            // テクセルごとの粒。±8%
            // Noise per texel. ±8%.
            const float grain = 0.92f + 0.16f * hash_to_float(x, y, 4);
            texture.texels[y * size + x] = scale_color(base, grain);
        }
    }
    return texture;
}

// 度をラジアンに直す。sin と cos はラジアンで受け取るため
// Convert degrees to radians because sin and cos take radians.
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

// 行列 × 行列。2つの動きを、1つの行列にまとめる。右側の行列から順に効く
// Matrix multiplication. Combine two transforms into one matrix. The right-hand matrix is applied first.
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

// x 軸のまわりに angle だけ回す行列。プラスの角度だと、手前が上がって、奥が下がる
// A matrix that rotates around the x-axis by angle. A positive angle raises the front and lowers the back.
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

// 透視投影の行列。カメラは原点にいて、+Z（奥）を向いている。fov_y は縦の視野角（ラジアン）、aspect は画面の横 ÷ 縦
// この行列を掛けて w で割ると、z が near_z で 0、far_z で 1 になる
// Perspective projection matrix. The camera is at the origin and looks along +Z. fov_y is the vertical field of view in radians; aspect is screen width divided by height.
// After multiplying and dividing by w, z is 0 at near_z and 1 at far_z.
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

// カメラ。位置と向きで決まる。向きは、左右の向き（ヨー）と上下の向き（ピッチ）の2つの角度（ラジアン）
// ヨーは、0 で +Z（奥）を向き、増やすと右へ回る。ピッチは、0 で水平を向き、増やすと下を向く
// Camera. It has a position and an orientation, described by two angles in radians: yaw (left and right) and pitch (up and down).
// At yaw 0, it faces +Z (away); increasing yaw turns right. At pitch 0, it looks level; increasing pitch looks down.
struct Camera {
    Vec3 position;
    float yaw;
    float pitch;
};

// ビュー行列。世界の位置を、カメラから見た位置に直す。カメラの動きの逆を、世界に掛ける（#12 と同じ）
// View matrix. Converts world positions to camera space. Apply the inverse of the camera movement to the world (same as #12).
Mat4 make_view(const Camera& camera) {
    const Vec3 p = camera.position;
    return rotate_x(-camera.pitch) * rotate_y(-camera.yaw) * translate(-p.x, -p.y, -p.z);
}

// 頂点。透視投影まで掛け終わった位置（w で割る前）と、UV を持つ
// Vertex with UV and position after perspective projection, before dividing by w.
struct Vertex {
    Vec4 position;
    Vec2 uv;
};

// 画面の上に置いた頂点。w で割ったあとの位置と、混ぜるのに要る 1 / w、UV を持つ
// A vertex placed on screen. It stores its position after dividing by w, 1 / w for interpolation, and UV.
struct ScreenVertex {
    // x, y は画面のピクセルの位置。z は w で割ったあとの深度（0 が手前、1 が奥）
    // x and y are screen pixel positions. z is depth after dividing by w (0 is near, 1 is far).
    Vec3 position;  
    float inv_w;  // 1 / w
    Vec2 uv;
};

// w で割ってから、画面のピクセルの位置と深度にする（#12 と同じ）
// Divide by w to get screen pixel position and depth (same as #12).
ScreenVertex to_screen(const Canvas& canvas, const Vertex& vertex) {
    const Vec4 clip = vertex.position;
    const float nx = clip.x / clip.w;
    const float ny = clip.y / clip.w;
    const float depth = clip.z / clip.w;
    const float sx = (nx + 1.0f) * 0.5f * static_cast<float>(canvas.width);
    const float sy = (1.0f - ny) * 0.5f * static_cast<float>(canvas.height);
    return ScreenVertex{Vec3{sx, sy, depth}, 1.0f / clip.w, vertex.uv};
}

// 頂点が、ニアの面より後ろ（カメラの側）にあるか
// Whether the vertex is behind the near plane (on the camera side).
bool is_behind(const Vertex& vertex) {
    return vertex.position.z < 0.0f;
}

// 2つの頂点の間を、割合 t（0 で a、1 で b）で混ぜる
// Interpolate between two vertices using t (0 gives a, 1 gives b).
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

// 辺 a → b が、ニアの面を横切る点を返す。a は前、b は後ろ（#12 と同じ）
// Return where edge a → b crosses the near plane. a is in front and b is behind, as in #12.
Vertex cut_edge(const Vertex& a, const Vertex& b) {
    const float t = a.position.z / (a.position.z - b.position.z);
    return lerp(a, b, t);
}

// 三角形 a, b, c を、ニアの面で切る。残った三角形を、頂点3つずつ out の後ろに足していく（#12 と同じ）
// Clip triangle a, b, c against the near plane. Append each remaining triangle to out, three vertices at a time (same as #12).
void clip_near(const Vertex& a, const Vertex& b, const Vertex& c, std::vector<Vertex>& out) {
    const Vertex v[3] = {a, b, c};
    const bool behind[3] = {is_behind(a), is_behind(b), is_behind(c)};
    const int behind_count = (behind[0] ? 1 : 0) + (behind[1] ? 1 : 0) + (behind[2] ? 1 : 0);

    if (behind_count == 0) {
        out.push_back(a);
        out.push_back(b);
        out.push_back(c);
        return;
    }
    if (behind_count == 3) {
        return;
    }

    // 1つだけ前後が違う頂点（仲間はずれ）を p とする。p の次を q、その次を r と呼ぶ
    // Call the vertex that differs in depth from the other two p (the odd one out). Call the next vertex q and the last one r.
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
        const Vertex pq = cut_edge(p, q);
        const Vertex pr = cut_edge(p, r);
        out.push_back(p);
        out.push_back(pq);
        out.push_back(pr);
    } else {
        const Vertex pq = cut_edge(q, p);
        const Vertex rp = cut_edge(r, p);
        out.push_back(q);
        out.push_back(r);
        out.push_back(rp);
        out.push_back(q);
        out.push_back(rp);
        out.push_back(pq);
    }
}

// 三角形の集まり。頂点ごとの値の並びと、三角形の番号の並びを、別々に持つ
// A collection of triangles. Store the per-vertex values and the triangle indices in separate arrays.
struct Mesh {
    std::vector<Vec3> positions;  // 頂点の位置 / Vertex position.
    std::vector<Vec2> uvs;  // 頂点ごとの UV。positions と同じ数 / UV for each vertex, with the same count as positions.
    // 3つで1つの三角形。positions の何番目の頂点を使うかの番号（0 から数える）
    // One triangle made from three vertex indices into positions (counting from 0).
    std::vector<int> indices;  
};

// 寝かせた床。y = 0 の平らな面で、真ん中が原点。横は x が -half_width〜half_width、奥行きは z が -half_depth〜half_depth（#11 と同じ）
// cells_x × cells_z 個のタイルに分けて作る。UV は、右へ 0〜repeat_u、奥へ 0〜repeat_v。1 を超えると、画像が繰り返される
// A flat floor at y = 0, centered at the origin. It spans -half_width to half_width on x and -half_depth to half_depth on z (same as #11).
// Build it from cells_x × cells_z tiles. UVs run from 0 to repeat_u to the right and 0 to repeat_v toward the back. Values above 1 repeat the image.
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

// 三角形 a, b, c の上で、画面の位置 p に来る UV を返す（透視補正つき。#15 と同じ）
// Return the UV at screen position p on triangle a, b, c, with perspective correction (same as #15).
Vec2 interpolate_uv(const ScreenVertex& a, const ScreenVertex& b, const ScreenVertex& c, Vec2 p) {
    const Vec2 a_xy = Vec2{a.position.x, a.position.y};
    const Vec2 b_xy = Vec2{b.position.x, b.position.y};
    const Vec2 c_xy = Vec2{c.position.x, c.position.y};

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

// a, b, c を頂点とする三角形の中を、画像で塗る（#15 の fill_triangle から、光の計算と確かめ用の表示を外したもの）
// 床は全部が同じ向きなので、光を当てても、全体が同じ明るさになるだけ。実験に関係しないので、外した
// mips は、貼る画像を、段ごとに並べた配列。use_mips が true なら、#15 と同じに、段を選んでトライリニアで読む。false なら、0段目だけを、バイリニアで読む（#14 と同じ）
// cache が nullptr でなければ、テクセルを読むたびに数える。show_miss が true なら、棚になかったテクセルを読んだピクセルを、赤く塗る
// Rasterize the triangle with vertices a, b, and c into the image (same as fill_triangle in #15, but without lighting or debug views).
// The floor faces one direction, so lighting would only make the whole floor the same brightness. It is not part of this experiment, so omit it.
// mips is an array of texture images, one for each mip level. If use_mips is true, select a level and use trilinear filtering as in #15. If false, use only level 0 with bilinear filtering (same as #14).
// If cache is not nullptr, count each texel read. If show_miss is true, draw pixels that read texels missing from the cache in red.
void fill_triangle(Canvas& canvas, std::vector<float>& depth_buffer, const ScreenVertex& a, const ScreenVertex& b, const ScreenVertex& c, const std::vector<Texture>& mips, bool use_mips, Cache* cache, bool show_miss) {
    const Vec2 a_xy = Vec2{a.position.x, a.position.y};
    const Vec2 b_xy = Vec2{b.position.x, b.position.y};
    const Vec2 c_xy = Vec2{c.position.x, c.position.y};

    // 三角形全体の面積の2倍。0 のときは割れないので、塗らずに終わる
    // Twice the area of the whole triangle. If it is 0, division is not possible, so skip filling it.
    const float area = edge_function(a_xy, b_xy, c_xy);
    if (area <= 0.0f) {
        return;
    }

    // 三角形をぎりぎり囲む四角形を、画面の中に切り詰めて、整数にする（#12 と同じ）
    // The tight bounding rectangle of a triangle, clipped to the screen and converted to integers (same as #12).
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

    const bool top_left0 = is_top_left(b_xy, c_xy);
    const bool top_left1 = is_top_left(c_xy, a_xy);
    const bool top_left2 = is_top_left(a_xy, b_xy);

    const Color miss_color = from_hex(0xFF2020);

    for (int y = min_y; y <= max_y; y++) {
        for (int x = min_x; x <= max_x; x++) {
            // ピクセルの代表は、真ん中（+0.5）の点
            // Represent a pixel by its center point (+0.5).
            const Vec2 p = {static_cast<float>(x) + 0.5f, static_cast<float>(y) + 0.5f};

            const float e0 = edge_function(b_xy, c_xy, p);
            const float e1 = edge_function(c_xy, a_xy, p);
            const float e2 = edge_function(a_xy, b_xy, p);

            if (covers(e0, top_left0) && covers(e1, top_left1) && covers(e2, top_left2)) {
                const float b0 = e0 / area;
                const float b1 = e1 / area;
                const float b2 = e2 / area;
                const float depth = b0 * a.position.z + b1 * b.position.z + b2 * c.position.z;

                // 今までに塗ったものより手前のときだけ、色を取って塗る（深度テスト）
                // Sample and draw the color only if it is closer than what has been drawn so far (depth test).
                const int index = y * canvas.width + x;
                if (depth < depth_buffer[index]) {
                    depth_buffer[index] = depth;

                    const Vec2 uv = interpolate_uv(a, b, c, p);

                    // このピクセルの色を取るあいだに、棚になかった箱があったかを調べるため、取る前の外れの回数を覚えておく
                    // Save the miss count before this read so we can tell whether this pixel sampled a cache miss.
                    const long long misses_before = (cache != nullptr) ? cache->miss_count : 0;

                    Color color = {};
                    if (use_mips) {
                        // ミップレベル（使う段の番号）を求める。#15 と同じ
                        // 右と下のピクセルの UV との差が、画像の上で何テクセルになるか。大きいほうに合わせて、log2 で段にする
                        // Find the mip level to use. Same as #15.
                        // Measure how many texels in the image correspond to the UV change to the right and down by one pixel. Use the larger value and take log2 to get the level.
                        const Vec2 uv_right = interpolate_uv(a, b, c, Vec2{p.x + 1.0f, p.y});
                        const Vec2 uv_down = interpolate_uv(a, b, c, Vec2{p.x, p.y + 1.0f});
                        const float du_dx = (uv_right.x - uv.x) * static_cast<float>(mips[0].width);
                        const float dv_dx = (uv_right.y - uv.y) * static_cast<float>(mips[0].height);
                        const float du_dy = (uv_down.x - uv.x) * static_cast<float>(mips[0].width);
                        const float dv_dy = (uv_down.y - uv.y) * static_cast<float>(mips[0].height);
                        const float step_x = std::sqrt(du_dx * du_dx + dv_dx * dv_dx);
                        const float step_y = std::sqrt(du_dy * du_dy + dv_dy * dv_dy);
                        float level = std::log2(std::max(step_x, step_y));
                        level = std::min(std::max(0.0f, level), static_cast<float>(mips.size()) - 1.0f);
                        color = sample_trilinear(mips, uv.x, uv.y, level, cache);
                    } else {
                        color = sample_bilinear(mips[0], uv.x, uv.y, cache);
                    }

                    if (cache != nullptr) {
                        const bool has_miss = cache->miss_count > misses_before;
                        cache->pixel_count++;
                        if (has_miss) {
                            cache->missed_pixel_count++;
                        }
                        if (show_miss && has_miss) {
                            color = miss_color;
                        }
                    }
                    set_pixel(canvas, x, y, color);
                }
            }
        }
    }
}

// mesh の三角形を、1つずつ塗る。裏を向いた三角形は、塗らずに捨てる（#12 の draw_mesh から、光と法線を外したもの）
// Draw each triangle in mesh. Skip triangles that face away (same as draw_mesh in #12, but without lighting or normals).
void draw_mesh(Canvas& canvas, std::vector<float>& depth_buffer, const Mesh& mesh, const Mat4& model, const Mat4& view_projection, const std::vector<Texture>& mips, bool use_mips, Cache* cache, bool show_miss) {
    // 頂点を先に全部、透視投影まで掛け終わった頂点（w で割る前）にする。w で割るのは、三角形を切ったあと
    // Convert all vertices first to positions after perspective projection, before dividing by w. Divide by w after clipping the triangle.
    std::vector<Vertex> vertices;
    vertices.reserve(mesh.positions.size());
    for (size_t i = 0; i < mesh.positions.size(); i++) {
        const Vec3 p = mesh.positions[i];
        const Vec4 placed = model * Vec4{p.x, p.y, p.z, 1.0f};
        vertices.push_back(Vertex{view_projection * placed, mesh.uvs[i]});
    }

    // 1つの三角形を切った結果を入れる場所。三角形ごとに空にして使い回す
    // Storage for the result of clipping one triangle. Reuse it by clearing it for each triangle.
    std::vector<Vertex> pieces;

    const int triangle_count = static_cast<int>(mesh.indices.size() / 3);
    for (int i = 0; i < triangle_count; i++) {
        pieces.clear();
        clip_near(vertices[mesh.indices[i * 3]], vertices[mesh.indices[i * 3 + 1]], vertices[mesh.indices[i * 3 + 2]], pieces);

        const int piece_count = static_cast<int>(pieces.size() / 3);
        for (int k = 0; k < piece_count; k++) {
            const ScreenVertex a = to_screen(canvas, pieces[k * 3]);
            const ScreenVertex b = to_screen(canvas, pieces[k * 3 + 1]);
            const ScreenVertex c = to_screen(canvas, pieces[k * 3 + 2]);

            // 画面の上で反時計回りなら、裏を向いている。塗る前に捨てる（背面カリング）
            // If the triangle is counterclockwise on screen, it faces away. Discard it before drawing (back-face culling).
            const Vec2 a_xy = Vec2{a.position.x, a.position.y};
            const Vec2 b_xy = Vec2{b.position.x, b.position.y};
            const Vec2 c_xy = Vec2{c.position.x, c.position.y};
            if (edge_function(a_xy, b_xy, c_xy) <= 0.0f) {
                continue;
            }
            fill_triangle(canvas, depth_buffer, a, b, c, mips, use_mips, cache, show_miss);
        }
    }
}

// 床のメッシュを作る大きさ。横 120 m、奥行き 100 m。カメラの後ろ 10 m から、前 90 m まで続く
// 画像1枚は、世界の 4 m 四方に貼る。だから、画像が 1024 × 1024 なら、1 m あたり 256 テクセル
// 10 m ごとのタイルに分けて作る。ニアの面で切るのは、カメラのすぐ近くのタイルだけで済む
// Floor mesh size: 120 m wide and 100 m deep, extending from 10 m behind the camera to 90 m in front.
// One image covers 4 m by 4 m in world space. If the image is 1024 × 1024, that is 256 texels per meter.
// Build it in 10 m tiles, so only tiles near the camera need near-plane clipping.
const float floor_half_width = 60.0f;
const float floor_half_depth = 50.0f;
const float floor_center_z = 40.0f;
const float tile_world_size = 4.0f;

// 1フレーム分の絵を描く。背景（空）と深度バッファを塗り直してから、床を描く
// cache が nullptr でなければ、棚を空にしてから、数えながら描く
// Draw one frame. Clear the background (sky) and depth buffer, then draw the floor.
// If cache is not nullptr, clear the cache and count while drawing.
void render_scene(Canvas& canvas, std::vector<float>& depth_buffer, const Mesh& floor_mesh, const std::vector<Texture>& mips, bool use_mips, const Mat4& view_projection, Cache* cache, bool show_miss) {
    const Color sky = from_hex(0x86B4E0);
    std::fill(canvas.pixels.begin(), canvas.pixels.end(), sky);
    std::fill(depth_buffer.begin(), depth_buffer.end(), 1.0f);
    if (cache != nullptr) {
        clear_cache(*cache);
    }
    draw_mesh(canvas, depth_buffer, floor_mesh, translate(0.0f, 0.0f, floor_center_z), view_projection, mips, use_mips, cache, show_miss);
}

// render_scene の時間（ミリ秒）を測りながら描く。画面に映す処理（present）や、数字を書く処理は含めない
// Draw while measuring the time spent in render_scene (milliseconds). Do not include presenting the image or drawing the numbers.
double render_timed(Canvas& canvas, std::vector<float>& depth_buffer, const Mesh& floor_mesh, const std::vector<Texture>& mips, bool use_mips, const Mat4& view_projection, Cache* cache, bool show_miss) {
    const auto start = std::chrono::steady_clock::now();
    render_scene(canvas, depth_buffer, floor_mesh, mips, use_mips, view_projection, cache, show_miss);
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
}

// 高さ 5 ピクセルの小さな文字。幅は 3 ピクセルが基本で、M と W は 5、N と K は 4。# のところが点く。数字と、画面に出す言葉に使う字だけ
// 外のフォントや Windows の文字の描き方は使わず、ここに持っておく
// Custom 5-pixel-high text. Usually 3 pixels wide; M and W are 5, and N and K are 4. # lights up the hash symbol. Includes only digits and letters used in on-screen text.
// Use this built-in font instead of an external font or Windows text rendering.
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
    {'%', {"# #", "  #", " # ", "#  ", "# #"}},
    {'A', {" # ", "# #", "###", "# #", "# #"}},
    {'B', {"## ", "# #", "## ", "# #", "## "}},
    {'C', {"###", "#  ", "#  ", "#  ", "###"}},
    {'D', {"## ", "# #", "# #", "# #", "## "}},
    {'E', {"###", "#  ", "###", "#  ", "###"}},
    {'F', {"###", "#  ", "###", "#  ", "#  "}},
    {'H', {"# #", "# #", "###", "# #", "# #"}},
    {'I', {"###", " # ", " # ", " # ", "###"}},
    {'K', {"#  #", "# # ", "##  ", "# # ", "#  #"}},
    {'M', {"#   #", "## ##", "# # #", "#   #", "#   #"}},
    {'N', {"#  #", "## #", "# ##", "#  #", "#  #"}},
    {'O', {"###", "# #", "# #", "# #", "###"}},
    {'P', {"###", "# #", "###", "#  ", "#  "}},
    {'R', {"## ", "# #", "## ", "# #", "# #"}},
    {'S', {" ##", "#  ", " # ", "  #", "## "}},
    {'T', {"###", " # ", " # ", " # ", " # "}},
    {'U', {"# #", "# #", "# #", "# #", "###"}},
    {'V', {"# #", "# #", "# #", "# #", " # "}},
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

// 運んだ量（KB）。棚になかった回数 × 64 バイト
// Transferred data in KB: cache misses × 64 bytes.
double moved_kb(const Cache& cache) {
    return static_cast<double>(cache.miss_count) * static_cast<double>(box_bytes) / 1024.0;
}

// 棚に当たった割合（%）。テクセルを読んだ回数のうち、棚にあった回数
// Cache hit rate (%): cache hits divided by the number of texel reads.
double hit_percent(const Cache& cache) {
    const long long reads = cache.hit_count + cache.miss_count;
    return (reads > 0) ? 100.0 * static_cast<double>(cache.hit_count) / static_cast<double>(reads) : 0.0;
}

// 赤く塗られるピクセルの割合（%）。色を取ったピクセルのうち、棚になかったテクセルを1つでも読んだピクセルの数
// Percentage of pixels colored red: sampled pixels that read at least one texel missing from the cache.
double red_percent(const Cache& cache) {
    return (cache.pixel_count > 0) ? 100.0 * static_cast<double>(cache.missed_pixel_count) / static_cast<double>(cache.pixel_count) : 0.0;
}

// 画面の上の (left, 0) から、1つのモードの数字を書く。後ろを暗くして、背景の絵の上でも読めるようにする
// counting が false なら、数えていないので、運んだ量と当たった割合は出さない
// Draw one mode number on screen, starting at (left, 0). Darken the area behind it so it stays readable over the image.
// If counting is false, do not show moved data or the hit rate because they are not being counted.
void draw_hud(Canvas& canvas, int left, bool use_mips, int texture_size, int cache_kb, bool counting, const Cache& cache, double frame_ms) {
    const int line_height = glyph_height + 2;
    fill_rect(canvas, left, 0, 66, (counting ? 7 : 5) * line_height + 2, from_hex(0x000000));

    const Color white = from_hex(0xF0F0F0);
    const Color yellow = from_hex(0xFFE000);
    char text[32];
    int y = 2;
    draw_text(canvas, use_mips ? "MIP" : "NO MIP", left + 2, y, yellow);
    y += line_height;
    std::snprintf(text, sizeof(text), "TEX %d", texture_size);
    draw_text(canvas, text, left + 2, y, white);
    y += line_height;
    std::snprintf(text, sizeof(text), "CACHE %d KB", cache_kb);
    draw_text(canvas, text, left + 2, y, white);
    y += line_height;
    if (counting) {
        std::snprintf(text, sizeof(text), "MOVED %.0f KB", moved_kb(cache));
        draw_text(canvas, text, left + 2, y, white);
        y += line_height;
        std::snprintf(text, sizeof(text), "HIT %.1f%%", hit_percent(cache));
        draw_text(canvas, text, left + 2, y, white);
        y += line_height;
        std::snprintf(text, sizeof(text), "RED %.1f%%", red_percent(cache));
        draw_text(canvas, text, left + 2, y, white);
        y += line_height;
    } else {
        draw_text(canvas, "COUNT OFF", left + 2, y, white);
        y += line_height;
    }
    std::snprintf(text, sizeof(text), "MS %.1f", frame_ms);
    draw_text(canvas, text, left + 2, y, white);
}

// 左右に並べたとき、運んだ量を、画面の下の棒で見せる。長いほうが max_length ピクセル。もう一方は、その比
// When placed side by side, show the amount transferred with bars at the bottom of the screen. The longer bar is max_length pixels; scale the other by the same ratio.
void draw_bars(Canvas& canvas, const Cache& without_mips, const Cache& with_mips) {
    const double left_kb = moved_kb(without_mips);
    const double right_kb = moved_kb(with_mips);
    const double largest = std::max(std::max(left_kb, right_kb), 1.0);
    const int max_length = 140;
    const int y = canvas.height - 14;
    const int left_length = static_cast<int>(left_kb / largest * max_length);
    const int right_length = static_cast<int>(right_kb / largest * max_length);

    // 数が小さくて棒が 0 ピクセルになっても、印として1ピクセルは出す
    // 左の棒は、赤く塗った絵の上でも見えるように、赤ではなく橙にする
    // Show at least one pixel as a marker even when a small count would make the bar 0 pixels wide.
    // Make the left bar orange instead of red so it remains visible over the red-tinted image.
    fill_rect(canvas, 2, y, std::max(left_length, 1), 4, from_hex(0xFFA000));
    fill_rect(canvas, canvas.width / 2 + 2, y, std::max(right_length, 1), 4, from_hex(0x40E040));
}

// 今の状態を、画面の下の小さな四角の印で示す。選ばれているものだけ明るい
// 左から順に、1 2 3（画像の大きさ）、4 5 6（ミップなし・あり・左右）、R（赤く塗る）、C（数える）
// Show the current state with small squares at the bottom of the screen. Only selected items are bright.
// From left to right: 1, 2, 3 (image size); 4, 5, 6 (no mipmap, mipmap, side by side); R (color red); C (count).
void draw_marks(Canvas& canvas, int size_index, int view_mode, bool show_miss, bool counting) {
    const Color lit = from_hex(0xF0F0F0);
    const Color dim = from_hex(0x40405A);
    const bool states[8] = {size_index == 0, size_index == 1, size_index == 2, view_mode == 0, view_mode == 1, view_mode == 2, show_miss, counting};
    const int y = canvas.height - 6;
    for (int k = 0; k < 8; k++) {
        fill_rect(canvas, 2 + k * 10, y, 8, 4, states[k] ? lit : dim);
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

// 画像を作る時間とメモリの量などをまとめた表の1行
// One row in the table that summarizes image creation time and memory use.
struct TextureInfo {
    int size;  // 画像の幅と高さ / Image width and height.
    int level_count;  // 段の数 / Number of mip levels.
    double image_seconds;  // 0段目を描く時間 / Time to draw level 0.
    double mipmap_seconds;  // 全部の段を作る時間 / Time to build all mip levels.
    double texels_all;  // 全部の段のテクセルの数 / Total number of texels in all mip levels.
};

// 全部の段のテクセルの数
// Total number of texels in all mip levels.
double count_texels(const std::vector<Texture>& mips) {
    double total = 0.0;
    for (const Texture& mip : mips) {
        total += static_cast<double>(mip.width) * static_cast<double>(mip.height);
    }
    return total;
}

// 数えた結果
// Counting results.
struct Measurement {
    long long reads;  // テクセルを読んだ回数 / Number of texel reads.
    long long misses;  // そのうち、棚になかった回数 / Number of cache misses.
    long long pixels;  // 色を取ったピクセルの数 / Number of pixels sampled.
    // そのうち、棚になかったテクセルを1つでも読んだピクセルの数
    // Number of pixels that read at least one texel that was not in the cache.
    long long missed_pixels;  
    // 数えずに描いた時間（ミリ秒）。何回か描いた中で一番短いもの。ほかの処理に邪魔された回を、避けるため
    // Time spent drawing without counting (milliseconds). Take the shortest of several runs to avoid runs interrupted by other work.
    double ms_plain;  
    double ms_counting;  // 数えながら描いた時間（ミリ秒） / Time spent drawing while counting (milliseconds).
};

// 1つの組み合わせ（画像の大きさ・ミップのあり・なし）で、同じ絵を何回か描いて、数と時間を測る
// Draw the same image several times for one combination of settings (image size and whether mipmaps are enabled), and measure the counts and time.
Measurement measure(Canvas& canvas, std::vector<float>& depth_buffer, const Mesh& floor_mesh, const std::vector<Texture>& mips, bool use_mips, const Mat4& view_projection, Cache& cache, int repeats) {
    Measurement result = {};
    for (int i = 0; i < repeats; i++) {
        const double ms = render_timed(canvas, depth_buffer, floor_mesh, mips, use_mips, view_projection, nullptr, false);
        result.ms_plain = (i == 0) ? ms : std::min(result.ms_plain, ms);
    }
    for (int i = 0; i < repeats; i++) {
        const double ms = render_timed(canvas, depth_buffer, floor_mesh, mips, use_mips, view_projection, &cache, false);
        result.ms_counting = (i == 0) ? ms : std::min(result.ms_counting, ms);
    }
    result.reads = cache.hit_count + cache.miss_count;
    result.misses = cache.miss_count;
    result.pixels = cache.pixel_count;
    result.missed_pixels = cache.missed_pixel_count;
    return result;
}

// 深度バッファのうち、何かが塗られたピクセル（1.0 より手前）の数。床が画面に何ピクセル映っているか
// Number of depth-buffer pixels with something drawn in front of 1.0. This is how many floor pixels appear on screen.
int count_painted(const std::vector<float>& depth_buffer) {
    int count = 0;
    for (float depth : depth_buffer) {
        if (depth < 1.0f) {
            count++;
        }
    }
    return count;
}

// 今のモードの数字を、コンソールに出す。数えていないとき（counting が false）は、時間だけ出す
// Print the current mode number in the console. When counting is false, print only the time.
void print_report(const char* name, int texture_size, int cache_kb, const Cache& cache, bool counting, double frame_ms) {
    std::printf("%s, texture %d x %d, cache %d KB (%d-way, %d-byte boxes)\n", name, texture_size, texture_size, cache_kb, cache.way_count, box_bytes);
    if (counting) {
        const long long reads = cache.hit_count + cache.miss_count;
        std::printf("  texel reads %lld: in the cache %lld (%.1f%%), not in the cache %lld -> moved from memory %.0f KB (%lld x %d bytes)\n", reads, cache.hit_count, hit_percent(cache), cache.miss_count, moved_kb(cache), cache.miss_count, box_bytes);
        std::printf("  pixels %lld: %lld read a box that was not in the cache (%.1f%%, the pixels painted in red with R)\n", cache.pixel_count, cache.missed_pixel_count, red_percent(cache));
        std::printf("  time %.2f ms (average of the last frames, counting included)\n", frame_ms);
    } else {
        std::printf("  counting is off. time %.2f ms (average of the last frames)\n", frame_ms);
    }
}

int main() {
    // 画像を作る。窓を出す前に作るのは、4096 × 4096 が Debug だと数秒かかり、その間、窓が固まって見えるため
    // 0段目は、コードで描いたレンガ。ミップマップは、#15 の make_mipmaps で作る。時間とメモリの量を、コンソールに出す
    // Build the image before opening the window. In Debug, a 4096 × 4096 image takes a few seconds to create, and the window would look frozen during that time.
    // Level 0 is a brick pattern drawn in code. Create the mipmaps with make_mipmaps from #15. Print the time and memory use to the console.
    const int texture_count = 3;
    const int texture_sizes[texture_count] = {256, 1024, 4096};
    std::vector<std::vector<Texture>> chains;
    TextureInfo infos[texture_count] = {};
    for (int i = 0; i < texture_count; i++) {
        const int size = texture_sizes[i];
        const auto image_start = std::chrono::steady_clock::now();
        const Texture base = make_brick_texture(size);
        const auto mipmap_start = std::chrono::steady_clock::now();
        chains.push_back(make_mipmaps(base));
        const auto done = std::chrono::steady_clock::now();

        infos[i].size = size;
        infos[i].level_count = static_cast<int>(chains.back().size());
        infos[i].image_seconds = std::chrono::duration<double>(mipmap_start - image_start).count();
        infos[i].mipmap_seconds = std::chrono::duration<double>(done - mipmap_start).count();
        infos[i].texels_all = count_texels(chains.back());

        // メモリの量は、4バイトのテクセルとして数える。1 MB は 1024 × 1024 バイト
        // Memory use is counted as 4-byte texels. 1 MB is 1024 × 1024 bytes.
        const double base_mb = static_cast<double>(size) * static_cast<double>(size) * bytes_per_texel / (1024.0 * 1024.0);
        const double all_mb = infos[i].texels_all * bytes_per_texel / (1024.0 * 1024.0);
        const double real_mb = infos[i].texels_all * sizeof(Color) / (1024.0 * 1024.0);
        std::printf("texture %d x %d: drawn in %.2f s, mipmaps (%d levels) made in %.2f s, memory as 4-byte texels: %.1f MB for level 0 only, %.1f MB with all levels (%.3f times). this program keeps %d bytes per texel: %.1f MB with all levels\n", size, size, infos[i].image_seconds, infos[i].level_count, infos[i].mipmap_seconds, base_mb, all_mb, all_mb / base_mb, static_cast<int>(sizeof(Color)), real_mb);
    }

    Canvas canvas(320, 180, 4);  // 320×180 の絵を、4倍に拡大して表示する / Display a 320x180 image enlarged 4 times.

    // 床。横 120 m、奥行き 100 m。UV は、画像1枚が 4 m 四方になるように決める。10 m ごとのタイルに分ける
    // Floor: 120 m wide and 100 m deep. Set UVs so one image covers 4 m by 4 m. Divide it into tiles every 10 m.
    const Mesh floor_mesh = make_floor(floor_half_width, floor_half_depth, 2.0f * floor_half_width / tile_world_size, 2.0f * floor_half_depth / tile_world_size, 12, 10);

    // 透視投影の行列。縦の視野角は 50 度。ニアは 0.1、ファーは 100。#07 から、この値を使っている
    // Perspective projection matrix with a 50-degree vertical field of view, near = 0.1, and far = 100. These values have been used since #07.
    const float aspect = static_cast<float>(canvas.width) / static_cast<float>(canvas.height);
    const Mat4 projection = perspective(to_radians(50.0f), aspect, 0.1f, 100.0f);

    // カメラ。床の上に立って、まっすぐ奥を見て始める。目の高さは 1.6。少しだけ下を向いて、地平線を画面の上のほうに置く
    // 数を比べるときは、いつもこの姿勢で描く（T キーの表）
    // Start on the floor, facing straight ahead. Eye height is 1.6. Look slightly down so the horizon is near the top of the screen.
    // Use this same pose whenever comparing counts (the T-key table).
    const Camera start_camera = {Vec3{0.0f, 1.6f, 0.0f}, 0.0f, to_radians(8.0f)};
    Camera camera = start_camera;

    // 歩く速さ、見回す速さ、上下に見回せる限り。#12 と同じ
    // Movement speed, look speed, and maximum vertical look angle. Same as #12.
    const float walk_speed = 3.0f;
    const float mouse_sensitivity = 0.003f;
    const float key_turn_speed = 1.0f;
    const float max_pitch = to_radians(89.0f);

    // 深度バッファ。画面のピクセル1つにつき、深度を1つ覚えておく
    // Depth buffer. Store one depth value per screen pixel.
    std::vector<float> depth_buffer(canvas.width * canvas.height, 1.0f);

    // 手元の棚。ミップなしの絵と、ミップありの絵に、1つずつ持つ。大きさは、K キーで切り替える
    // Cache. Keep one image without mipmaps and one with mipmaps. Press K to switch their size.
    const int cache_ways = 8;
    const int cache_size_list[4] = {8, 32, 128, 512};
    int cache_index = 1;
    Cache caches[2] = {make_cache(cache_size_list[cache_index], cache_ways), make_cache(cache_size_list[cache_index], cache_ways)};

    // 今の設定。最初は、1024 × 1024 の画像を、左右に並べる
    // Current settings. Start with two 1024 × 1024 images side by side.
    int size_index = 1;
    // 0 はミップなし、1 はミップあり、2 は左右に並べる
    // 0 means no mipmaps, 1 means mipmaps, and 2 places them side by side.
    int view_mode = 2;  
    bool show_miss = false;
    bool counting = true;
    bool was_down[256] = {};

    // 絵を作る時間（最近のフレームの平均）。[0] がミップなし、[1] がミップあり。設定を切り替えたら、数え直す
    // Image creation time (recent frame average). [0] is without mipmaps; [1] is with mipmaps. Reset the count after changing a setting.
    double frame_ms[2] = {};
    bool has_frame_ms[2] = {};

    // 今のフレームの数字を、コンソールに出すか
    // Whether to print the current frame number in the console.
    bool report = true;

    std::printf("1 2 3: texture size 256 / 1024 / 4096   4: no mipmaps   5: mipmaps   6: side by side (left: no mipmaps, right: mipmaps)\n");
    std::printf("R: paint the pixels that read a box not in the cache in red   C: counting on / off (counting is slow)   K: cache size\n");
    std::printf("T: count the 6 combinations from the start pose and print a table   I: print the numbers   0: back to the start   W A S D, mouse drag, arrow keys: walk and look   Esc: quit\n");

    while (canvas.update()) {
        if (canvas.is_key_down(key_escape)) {
            break;
        }

        // 設定の切り替え。押された瞬間だけ反応する
        // Toggle a setting only on the press edge.
        const bool is_1 = key_pressed(canvas, '1', was_down);
        const bool is_2 = key_pressed(canvas, '2', was_down);
        const bool is_3 = key_pressed(canvas, '3', was_down);
        const bool is_4 = key_pressed(canvas, '4', was_down);
        const bool is_5 = key_pressed(canvas, '5', was_down);
        const bool is_6 = key_pressed(canvas, '6', was_down);
        const bool is_r = key_pressed(canvas, 'R', was_down);
        const bool is_c = key_pressed(canvas, 'C', was_down);
        const bool is_k = key_pressed(canvas, 'K', was_down);
        const bool is_t = key_pressed(canvas, 'T', was_down);
        const bool is_i = key_pressed(canvas, 'I', was_down);
        const bool is_0 = key_pressed(canvas, '0', was_down);

        if (is_1 || is_2 || is_3) {
            size_index = is_1 ? 0 : (is_2 ? 1 : 2);
            report = true;
        }
        if (is_4 || is_5 || is_6) {
            view_mode = is_4 ? 0 : (is_5 ? 1 : 2);
            report = true;
        }
        if (is_r) {
            show_miss = !show_miss;
        }
        if (is_c) {
            counting = !counting;
            report = true;
        }
        if (is_k) {
            cache_index = (cache_index + 1) % 4;
            caches[0] = make_cache(cache_size_list[cache_index], cache_ways);
            caches[1] = make_cache(cache_size_list[cache_index], cache_ways);
            report = true;
        }
        if (is_i) {
            report = true;
        }
        if (is_0) {
            camera = start_camera;
        }
        if (is_1 || is_2 || is_3 || is_4 || is_5 || is_6 || is_c || is_k) {
            has_frame_ms[0] = false;
            has_frame_ms[1] = false;
        }

        // T：6つの組み合わせを、決まったカメラで数えて、表を出す。数えている間は、窓が止まる
        // T: Count the six combinations with a fixed camera and show a table. The window freezes while counting.
        if (is_t) {
            const Mat4 start_view_projection = projection * make_view(start_camera);
            std::printf("measuring: 6 combinations from the start pose, cache %d KB (%d-way, %d-byte boxes), the window stops for a while...\n", cache_size_list[cache_index], cache_ways, box_bytes);
            const int measure_repeats = 5;
            Measurement results[texture_count][2] = {};
            Cache table_cache = make_cache(cache_size_list[cache_index], cache_ways);
            int painted = 0;
            for (int i = 0; i < texture_count; i++) {
                for (int m = 0; m < 2; m++) {
                    results[i][m] = measure(canvas, depth_buffer, floor_mesh, chains[i], m == 1, start_view_projection, table_cache, measure_repeats);
                    painted = count_painted(depth_buffer);
                }
            }
            std::printf("floor pixels on the screen: %d of %d. time is the best of %d runs (compare only the numbers from one build: Debug with Debug)\n", painted, canvas.width * canvas.height, measure_repeats);
            std::printf("%-12s %-8s %10s %10s %10s %10s %7s %7s %10s %10s\n", "texture", "mipmaps", "reads", "in cache", "not in", "moved KB", "hit %", "red %", "ms plain", "ms count");
            for (int i = 0; i < texture_count; i++) {
                for (int m = 0; m < 2; m++) {
                    const Measurement& r = results[i][m];
                    char name[32];
                    std::snprintf(name, sizeof(name), "%d x %d", texture_sizes[i], texture_sizes[i]);
                    std::printf("%-12s %-8s %10lld %10lld %10lld %10.0f %7.1f %7.1f %10.2f %10.2f\n", name, (m == 1) ? "yes" : "no", r.reads, r.reads - r.misses, r.misses, static_cast<double>(r.misses) * box_bytes / 1024.0, 100.0 * static_cast<double>(r.reads - r.misses) / static_cast<double>(std::max(r.reads, 1LL)), 100.0 * static_cast<double>(r.missed_pixels) / static_cast<double>(std::max(r.pixels, 1LL)), r.ms_plain, r.ms_counting);
                }
            }
            std::printf("moved without mipmaps / with mipmaps:");
            for (int i = 0; i < texture_count; i++) {
                std::printf("  %d x %d: %.1f times", texture_sizes[i], texture_sizes[i], static_cast<double>(results[i][0].misses) / static_cast<double>(std::max(results[i][1].misses, 1LL)));
            }
            std::printf("\n");
            std::printf("with mipmaps, moved at the largest texture / at the smallest: %.2f times. without mipmaps: %.1f times\n", static_cast<double>(results[texture_count - 1][1].misses) / static_cast<double>(std::max(results[0][1].misses, 1LL)), static_cast<double>(results[texture_count - 1][0].misses) / static_cast<double>(std::max(results[0][0].misses, 1LL)));
            has_frame_ms[0] = false;
            has_frame_ms[1] = false;
        }

        // 歩く・見回す。#12 と同じ
        // Move and look around. Same as #12.
        const float dt = std::min(canvas.delta_time, 0.1f);
        if (canvas.is_mouse_down(0)) {
            camera.yaw += canvas.mouse_dx * mouse_sensitivity;
            camera.pitch += canvas.mouse_dy * mouse_sensitivity;
        }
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
        camera.pitch = std::clamp(camera.pitch, -max_pitch, max_pitch);

        // 歩く向きは、ヨーだけから作る。ピッチは使わない
        // Build the walking direction from yaw only. Do not use pitch.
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

        const Mat4 view_projection = projection * make_view(camera);
        const std::vector<Texture>& mips = chains[size_index];
        const int size = texture_sizes[size_index];
        const int cache_kb = cache_size_list[cache_index];

        // 絵を描く。数えるときは、モードごとの棚を渡す。数えないときは nullptr
        // 時間は、最近のフレームの平均。新しい値を 1 割だけ混ぜていく。設定を変えた直後は、新しい値から始める
        // Draw the image. Pass the cache for each mode while counting; pass nullptr otherwise.
        // Use the recent frame average for timing, blending in 10% of the new value. Start from the new value just after a setting changes.
        if (view_mode == 2) {
            // 左右に並べる。ミップなしの絵を全部描いて、左半分を取っておく。次にミップありの絵を全部描いて、左半分だけ、取っておいた絵に戻す
            // Show the images side by side. Draw the full image without mipmaps and save its left half. Then draw the full image with mipmaps and restore only its left half from the saved image.
            const double ms0 = render_timed(canvas, depth_buffer, floor_mesh, mips, false, view_projection, counting ? &caches[0] : nullptr, show_miss);
            const std::vector<Color> without_mips = canvas.pixels;
            const double ms1 = render_timed(canvas, depth_buffer, floor_mesh, mips, true, view_projection, counting ? &caches[1] : nullptr, show_miss);
            for (int y = 0; y < canvas.height; y++) {
                for (int x = 0; x < canvas.width / 2; x++) {
                    canvas.pixels[y * canvas.width + x] = without_mips[y * canvas.width + x];
                }
            }
            frame_ms[0] = has_frame_ms[0] ? frame_ms[0] * 0.9 + ms0 * 0.1 : ms0;
            frame_ms[1] = has_frame_ms[1] ? frame_ms[1] * 0.9 + ms1 * 0.1 : ms1;
            has_frame_ms[0] = true;
            has_frame_ms[1] = true;

            // 左右の境目に、縦の線を引く
            // Draw a vertical line at the boundary between the left and right sides.
            fill_rect(canvas, canvas.width / 2, 0, 1, canvas.height, from_hex(0xFFFFFF));
            draw_hud(canvas, 0, false, size, cache_kb, counting, caches[0], frame_ms[0]);
            draw_hud(canvas, canvas.width / 2 + 1, true, size, cache_kb, counting, caches[1], frame_ms[1]);
            if (counting) {
                draw_bars(canvas, caches[0], caches[1]);
            }
        } else {
            const int m = view_mode;
            const double ms = render_timed(canvas, depth_buffer, floor_mesh, mips, m == 1, view_projection, counting ? &caches[m] : nullptr, show_miss);
            frame_ms[m] = has_frame_ms[m] ? frame_ms[m] * 0.9 + ms * 0.1 : ms;
            has_frame_ms[m] = true;
            draw_hud(canvas, 0, m == 1, size, cache_kb, counting, caches[m], frame_ms[m]);
        }
        draw_marks(canvas, size_index, view_mode, show_miss, counting);

        if (report) {
            if (view_mode == 0 || view_mode == 2) {
                print_report("no mipmaps", size, cache_kb, caches[0], counting, frame_ms[0]);
            }
            if (view_mode == 1 || view_mode == 2) {
                print_report("mipmaps", size, cache_kb, caches[1], counting, frame_ms[1]);
            }
            report = false;
        }

        canvas.present();
    }
}
