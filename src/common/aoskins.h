// ALWAYS ON - plain skin set for the public source: a 5x7 dot font and one simple layout.
// The released package uses its own skins in place of this file (SKIN_DIR in build_sis.sh).
// Copyright (C) 2026 ΔN1 team. GPLv3, see LICENSE.
#ifndef AOSKINS_H
#define AOSKINS_H

// 5x7 dots, one byte per row, bit 4 = left column
struct AoDot { char ch; unsigned char r[7]; };
static const AoDot kAoDots[] = {
    {'0',{14,17,19,21,25,17,14}}, {'1',{4,12,4,4,4,4,14}},     {'2',{14,17,1,2,4,8,31}},
    {'3',{31,2,4,2,1,17,14}},     {'4',{2,6,10,18,31,2,2}},    {'5',{31,16,30,1,1,17,14}},
    {'6',{6,8,16,30,17,17,14}},   {'7',{31,1,2,4,8,8,8}},      {'8',{14,17,17,14,17,17,14}},
    {'9',{14,17,17,15,1,2,12}},   {'A',{14,17,17,31,17,17,17}},{'B',{30,17,17,30,17,17,30}},
    {'C',{14,17,16,16,16,17,14}}, {'D',{30,17,17,17,17,17,30}},{'E',{31,16,16,30,16,16,31}},
    {'F',{31,16,16,30,16,16,16}}, {'G',{14,17,16,23,17,17,15}},{'H',{17,17,17,31,17,17,17}},
    {'I',{14,4,4,4,4,4,14}},      {'J',{7,2,2,2,2,18,12}},     {'K',{17,18,20,24,20,18,17}},
    {'L',{16,16,16,16,16,16,31}}, {'M',{17,27,21,21,17,17,17}},{'N',{17,17,25,21,19,17,17}},
    {'O',{14,17,17,17,17,17,14}}, {'P',{30,17,17,30,16,16,16}},{'Q',{14,17,17,17,21,18,13}},
    {'R',{30,17,17,30,20,18,17}}, {'S',{15,16,16,14,1,1,30}},  {'T',{31,4,4,4,4,4,4}},
    {'U',{17,17,17,17,17,17,14}}, {'V',{17,17,17,17,17,10,4}}, {'W',{17,17,17,21,21,21,10}},
    {'X',{17,17,10,4,10,17,17}},  {'Y',{17,17,10,4,4,4,4}},    {'Z',{31,1,2,4,8,16,31}},
    {'-',{0,0,0,31,0,0,0}},       {'%',{24,25,2,4,8,19,3}},    {':',{0,12,12,0,12,12,0}},
    {'.',{0,0,0,0,0,12,12}},      {'/',{0,1,2,4,8,16,0}},      {'?',{14,17,1,2,4,0,4}},
};

static const AoDot *aoDotFind(int ch)
{
    if (ch >= 'a' && ch <= 'z') ch -= 32;
    for (unsigned i = 0; i < sizeof(kAoDots) / sizeof(kAoDots[0]); i++)
        if (kAoDots[i].ch == ch) return &kAoDots[i];
    return 0;
}

// Draws UTF-8 text with its top-left at x, y; cap = letter height. -> width. draw = 0 only measures.
static int aoText(AoCanvas &c, const char *s, int x, int y, int cap, int track, int t, ao_u16 col, int draw)
{
    const int cell = cap / 7 > 0 ? cap / 7 : 1;
    int w = 0;
    for (const unsigned char *p = (const unsigned char *)s; *p; p++) {
        int ch = *p;
        if (ch == 0xCE && p[1] == 0x94) { p++; ch = 'A'; }      // the triangle letter of the name
        else if (ch >= 0x80) {                              // other non-ASCII: skip continuation bytes, show "?"
            while ((p[1] & 0xC0) == 0x80) p++;
            ch = '?';
        }
        if (w) w += track + cell;
        if (ch == ' ') { w += 3 * cell; continue; }
        const AoDot *g = aoDotFind(ch);
        if (!g) g = aoDotFind('?');
        if (draw)
            for (int r = 0; r < 7; r++)
                for (int k = 0; k < 5; k++)
                    if (g->r[r] & (16 >> k)) aoFill(c, x + w + k * cell, y + r * cell, cell, cell, col);
        w += 5 * cell;
    }
    (void)t;
    return w;
}

static const char *aoSkinName(int skin)
{
    (void)skin;
    return "PLAIN";
}

// one layout for every skin number: HH:MM, the date and the battery under it
static void aoSkinDraw(AoCanvas &c, const AoState &s)
{
    const int land = c.lw > c.lh;
    const int big = land ? 70 : 56, small = 14;
    char hm[8], num[4];
    hm[0] = 0;
    aoItoa(s.hh, num, 2); aoCat(hm, num, sizeof(hm)); aoCat(hm, ":", sizeof(hm));
    aoItoa(s.mm, num, 2); aoCat(hm, num, sizeof(hm));
    char date[24]; aoDateStr(s, date, sizeof(date));
    char bat[12] = "";
    if (s.battPct >= 0) { aoItoa(s.battPct, bat, 1); aoCat(bat, " %", sizeof(bat)); }
    const int w = aoText(c, hm, 0, 0, big, 0, 1, kAoWhite, 0);
    const int h = big + 16 + small + 10 + small;
    int bx, by;
    aoPlace(c, s, w, h, 0, 0, 0, 0, &bx, &by);
    aoText(c, hm, bx, by, big, 0, 1, kAoWhite, 1);
    aoText(c, date, bx, by + big + 16, small, 2, 1, kAoGrey, 1);
    if (bat[0]) aoText(c, bat, bx, by + big + 16 + small + 10, small, 2, 1, s.charging ? kAoLime : kAoGrey, 1);
}

#endif
