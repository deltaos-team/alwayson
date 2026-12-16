// ALWAYS ON - always-on screen renderer. Portable C++98, no OS calls, no writable statics.
// The very same code draws the phone screen (inside the screensaver plugin), the skin previews
// in the settings app and the mock-up PNGs (tools/mock.cpp), so the mock-ups are pixel-exact.
//
// Everything is drawn as thin strokes and small squares into a 16-bit RGB565 buffer. Text is
// never drawn through a rotated gc: glyphs are own polylines, rotation is a point transform.
//
// Copyright (C) 2026 ΔN1 team. GPLv3, see LICENSE.
#ifndef AORENDER_H
#define AORENDER_H

typedef unsigned short ao_u16;

// skins: the number is also the last digit of the ECom implementation UID (see aouids.h)
enum { AoSkinMinimal = 1, AoSkinTriangle = 2, AoSkinViewfinder = 3, AoSkinPixel = 4, AoSkinTiny = 5,
       AoSkinAnalog = 6, AoSkinNixie = 7, AoSkinCount = 7 };

struct AoState {
    int hh, mm;
    int wday;            // 0 = Monday .. 6 = Sunday
    int day, month;      // month 1..12
    int battPct;         // -1 = unknown (hidden)
    int charging;        // 1 = charger connected and charging
    int skin;            // AoSkin*
    int minuteOfDay;     // burn-in shift seed
    int dayOfYear;
};
struct AoBox { int x0, y0, x1, y1; };      // lit bounding box, buffer coords, inclusive; x1 < x0 = nothing lit

// point transforms (logical canvas -> buffer)
enum { AoXfNone = 0, AoXfCw = 1, AoXfCcw = 2, AoXf180 = 3 };
// orientation setting
enum { AoOrAuto = 0, AoOrPortrait = 1, AoOrLandscape = 2, AoOrLandscapeRev = 3 };

struct AoCanvas {
    ao_u16 *buf; int bw, bh, stride;       // stride in pixels
    int xf, lw, lh;                         // transform + logical size
    int halo;                               // 1 = erase pass (fat black strokes, used under the triangle skin)
    AoBox box;
};

#define AO_RGB(r, g, b) ((ao_u16)((((r) >> 3) << 11) | (((g) >> 2) << 5) | ((b) >> 3)))
// all channels of every colour are either >= 0x80 or ~0: the picture survives a 1-bit-per-channel
// low-power display mode (white stays white, violet -> magenta, lime -> yellow, grey -> white).
static const ao_u16 kAoWhite  = 0xFFFF;
static const ao_u16 kAoViolet = AO_RGB(0x8A, 0x5C, 0xFF);
static const ao_u16 kAoLime   = AO_RGB(0xB6, 0xFF, 0x3B);
static const ao_u16 kAoGrey   = AO_RGB(0x9C, 0x9C, 0x9C);

// quarter sine, 256 steps per circle, Q14
static const short kAoSin[65] = {
    0,402,804,1205,1606,2006,2404,2801,3196,3590,3981,4370,4756,5139,5520,5897,6270,6639,7005,7366,7723,8076,8423,8765,
    9102,9434,9760,10080,10394,10702,11003,11297,11585,11866,12140,12406,12665,12916,13160,13395,13623,13842,14053,14256,
    14449,14635,14811,14978,15137,15286,15426,15557,15679,15791,15893,15986,16069,16143,16207,16261,16305,16340,16364,16379,16384 };

static inline int aoSin(int a)
{
    a &= 255;
    if (a < 64) return kAoSin[a];
    if (a < 128) return kAoSin[128 - a];
    if (a < 192) return -kAoSin[a - 128];
    return -kAoSin[256 - a];
}
static inline int aoCos(int a) { return aoSin(a + 64); }

static inline void aoResolve(AoCanvas &c, int orient)
{
    const int winLand = c.bw > c.bh;
    int xf = AoXfNone;
    if (!winLand) {
        if (orient == AoOrLandscape) xf = AoXfCw;
        else if (orient == AoOrLandscapeRev) xf = AoXfCcw;
    } else {
        if (orient == AoOrLandscapeRev) xf = AoXf180;
        else if (orient == AoOrPortrait) xf = AoXfCcw;
    }
    c.xf = xf;
    if (xf == AoXfCw || xf == AoXfCcw) { c.lw = c.bh; c.lh = c.bw; } else { c.lw = c.bw; c.lh = c.bh; }
}

static inline void aoPut(AoCanvas &c, int u, int v, ao_u16 col)
{
    if (u < 0 || v < 0 || u >= c.lw || v >= c.lh) return;
    int x, y;
    switch (c.xf) {
    case AoXfCw:  x = c.bw - 1 - v; y = u; break;             // landscape content on a portrait window, earpiece on the left
    case AoXfCcw: x = v; y = c.bh - 1 - u; break;
    case AoXf180: x = c.bw - 1 - u; y = c.bh - 1 - v; break;
    default:       x = u; y = v; break;
    }
    if (x < 0 || y < 0 || x >= c.bw || y >= c.bh) return;
    c.buf[y * c.stride + x] = col;
    if (col) {
        if (c.box.x1 < c.box.x0) { c.box.x0 = c.box.x1 = x; c.box.y0 = c.box.y1 = y; }
        else {
            if (x < c.box.x0) c.box.x0 = x;
            if (x > c.box.x1) c.box.x1 = x;
            if (y < c.box.y0) c.box.y0 = y;
            if (y > c.box.y1) c.box.y1 = y;
        }
    }
}

static inline void aoFill(AoCanvas &c, int u, int v, int w, int h, ao_u16 col)
{
    if (c.halo) { u -= 3; v -= 3; w += 6; h += 6; col = 0; }
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++) aoPut(c, u + i, v + j, col);
}

static inline void aoStamp(AoCanvas &c, int u, int v, int t, ao_u16 col)
{
    if (t <= 1 && !c.halo) { aoPut(c, u, v, col); return; }
    aoFill(c, u - (t - 1) / 2, v - (t - 1) / 2, t, t, col);
}

// dot > 1: dotted line, one pixel in every `dot`
static void aoLine(AoCanvas &c, int x0, int y0, int x1, int y1, int t, ao_u16 col, int dot)
{
    int dx = x1 - x0, dy = y1 - y0;
    const int sx = dx < 0 ? -1 : 1, sy = dy < 0 ? -1 : 1;
    if (dx < 0) dx = -dx;
    if (dy < 0) dy = -dy;
    int err = dx - dy, n = 0;
    for (;;) {
        if (dot <= 1 || (n % dot) == 0) aoStamp(c, x0, y0, t, col);
        n++;
        if (x0 == x1 && y0 == y1) break;
        const int e2 = 2 * err;
        if (e2 > -dy) { err -= dy; x0 += sx; }
        if (e2 < dx) { err += dx; y0 += sy; }
    }
}

static void aoDisc(AoCanvas &c, int cx, int cy, int r, ao_u16 col)
{
    for (int j = -r; j <= r; j++)
        for (int i = -r; i <= r; i++)
            if (i * i + j * j <= r * r + r) aoStamp(c, cx + i, cy + j, 1, col);
}


static void aoItoa(int v, char *out, int minDigits)
{
    char tmp[12]; int n = 0;
    if (v < 0) v = 0;
    do { tmp[n++] = (char)('0' + v % 10); v /= 10; } while (v && n < 11);
    while (n < minDigits && n < 11) tmp[n++] = '0';
    while (n) *out++ = tmp[--n];
    *out = 0;
}

static void aoCat(char *dst, const char *src, int cap)
{
    int n = 0;
    while (dst[n]) n++;
    while (*src && n < cap - 1) dst[n++] = *src++;
    dst[n] = 0;
}


// English, fixed-size rows (no pointer tables: keeps the DLL free of data relocations)
static const char kAoDays[7][4] = { "MON", "TUE", "WED", "THU", "FRI", "SAT", "SUN" };
static const char kAoMonths[12][4] = { "JAN", "FEB", "MAR", "APR", "MAY", "JUN", "JUL", "AUG", "SEP", "OCT", "NOV", "DEC" };


// "MON  14 DEC"
static void aoDateStr(const AoState &s, char *out, int cap)
{
    out[0] = 0;
    char num[12];
    aoCat(out, kAoDays[(s.wday % 7 + 7) % 7], cap);
    aoCat(out, "  ", cap);
    aoItoa(s.day, num, 1); aoCat(out, num, cap);
    aoCat(out, " ", cap);
    aoCat(out, kAoMonths[((s.month - 1) % 12 + 12) % 12], cap);
}


// burn-in protection: the block (plus pads) gets a new place every minute, covering the whole screen over time
static void aoPlace(const AoCanvas &c, const AoState &s, int bw, int bh, int padL, int padT, int padR, int padB, int *bx, int *by)
{
    const int margin = 14;
    int rx = c.lw - 2 * margin - bw - padL - padR;
    int ry = c.lh - 2 * margin - bh - padT - padB;
    if (rx < 0) rx = 0;
    if (ry < 0) ry = 0;
    const int m = s.minuteOfDay < 0 ? 0 : s.minuteOfDay;
    const int dy = s.dayOfYear < 0 ? 0 : s.dayOfYear;
    *bx = margin + padL + rx * ((m * 37) % 61) / 60;
    *by = margin + padT + ry * ((m * 23 + dy * 7) % 47) / 46;
}

// The skins: aoText(), aoSkinName(), aoSkinDraw(). This repository has a plain skin set;
// a build can replace src/common/aoskins.h with its own (SKIN_DIR, see build_sis.sh).
#define AO_DELTA "\xCE\x94"
#include "aoskins.h"

// Renders the whole screen. buf: RGB565, bw x bh, stride in pixels. Returns the lit box in *lit.
static void aoRender(ao_u16 *buf, int bw, int bh, int stride, int orient, const AoState &s, AoBox *lit)
{
    AoCanvas c;
    c.buf = buf; c.bw = bw; c.bh = bh; c.stride = stride; c.halo = 0;
    c.box.x0 = c.box.y0 = 0; c.box.x1 = c.box.y1 = -1;
    aoResolve(c, orient);
    for (int y = 0; y < bh; y++) { ao_u16 *row = buf + y * stride; for (int x = 0; x < bw; x++) row[x] = 0; }
    aoSkinDraw(c, s);
    if (lit) *lit = c.box;
}

#endif
