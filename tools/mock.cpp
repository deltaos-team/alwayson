// Host tool: renders the plugin's real output to PPM files (converted to PNG by mock.py).
// usage: mock <outdir>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include "../src/common/aorender.h"

static void save(const std::string &path, const std::vector<ao_u16> &b, int w, int h, int lowcolor)
{
    FILE *f = fopen(path.c_str(), "wb");
    if (!f) { perror(path.c_str()); return; }
    fprintf(f, "P6\n%d %d\n255\n", w, h);
    for (int i = 0; i < w * h; i++) {
        const ao_u16 p = b[i];
        unsigned char r = (unsigned char)(((p >> 11) & 31) * 255 / 31), g = (unsigned char)(((p >> 5) & 63) * 255 / 63), bl = (unsigned char)((p & 31) * 255 / 31);
        if (lowcolor) { r = r >= 128 ? 255 : 0; g = g >= 128 ? 255 : 0; bl = bl >= 128 ? 255 : 0; }
        fputc(r, f); fputc(g, f); fputc(bl, f);
    }
    fclose(f);
}

static AoState st(int skin, int hh, int mm, int batt, int chg, int minute)
{
    AoState s; memset(&s, 0, sizeof(s));
    s.hh = hh; s.mm = mm; s.wday = 0; s.day = 14; s.month = 12;
    s.battPct = batt; s.charging = chg; s.skin = skin;
    s.minuteOfDay = minute; s.dayOfYear = 347;
    return s;
}

static void shot(const std::string &dir, const std::string &name, int w, int h, int orient, const AoState &s, int lowcolor)
{
    std::vector<ao_u16> b(w * h);
    AoBox box;
    aoRender(&b[0], w, h, w, orient, s, &box);
    save(dir + "/" + name + ".ppm", b, w, h, lowcolor);
    int lit = 0;
    for (int i = 0; i < w * h; i++) if (b[i]) lit++;
    printf("%-34s %dx%d box x %d..%d y %d..%d lit %.2f%%\n", name.c_str(), w, h, box.x0, box.x1, box.y0, box.y1, 100.0 * lit / (w * h));
}

int main(int argc, char **argv)
{
    const std::string dir = argc > 1 ? argv[1] : ".";
    for (int k = 1; k <= AoSkinCount; k++) {
        const AoState s = st(k, k == 6 ? 10 : (k == 7 ? 19 : 23), k == 6 ? 9 : (k == 7 ? 47 : 58), 71, k == 2, 300 + 97 * k);
        const std::string base = std::string(1, (char)('0' + k)) + "_" + aoSkinName(k);
        shot(dir, base + "_portrait", 360, 640, AoOrAuto, s, 0);
        shot(dir, base + "_landscape", 640, 360, AoOrAuto, s, 0);
        shot(dir, base + "_lowcolor", 360, 640, AoOrAuto, s, 1);
    }
    // all digits and the extremes of the burn-in walk
    AoState d = st(AoSkinPixel, 12, 34, 100, 1, 0);
    shot(dir, "x_pixel_digits_a", 640, 360, AoOrAuto, d, 0);
    d.hh = 5; d.mm = 67; d.minuteOfDay = 1439; d.dayOfYear = 365;
    shot(dir, "x_pixel_digits_b", 640, 360, AoOrAuto, d, 0);
    d.skin = AoSkinAnalog; d.hh = 0; d.mm = 0; d.minuteOfDay = 60;
    shot(dir, "x_analog_midnight", 360, 640, AoOrAuto, d, 0);
    return 0;
}
