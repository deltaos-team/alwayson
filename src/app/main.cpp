// ALWAYS ON - settings app: pick a skin (with a live preview), switch the always-on screen on or off.
// Everything on screen is drawn by the same renderer as the sleeping screen itself.
// Copyright (C) 2026 ΔN1 team. GPLv3, see LICENSE.
#include <QApplication>
#include <QWidget>
#include <QImage>
#include <QPainter>
#include <QMouseEvent>
#include <QKeyEvent>
#include <QDateTime>
#include <cstring>
#include "aorender.h"
#include "aosettings.h"

#define AO_TITLE "ALW" AO_DELTA "YS ON"

static const int KW = 360, KH = 640;

struct Rect { int x, y, w, h; bool hit(int px, int py) const { return px >= x && py >= y && px < x + w && py < y + h; } };
static Rect mk(int x, int y, int w, int h) { Rect r = { x, y, w, h }; return r; }

static const Rect KExit   = { 262, 12, 86, 40 };
static const Rect KPrev   = { 12, 196, 60, 76 };
static const Rect KNext   = { 288, 196, 60, 76 };
static const Rect KPrevw  = { 90, 72, 180, 320 };    // the preview: the phone screen at half size
static const Rect KToggle = { 24, 470, 312, 56 };

class AoWidget : public QWidget
{
public:
    AoWidget() : m_ui(KW, KH, QImage::Format_RGB16), m_shot(KW, KH, QImage::Format_RGB16), m_err(0)
    {
        setAttribute(Qt::WA_OpaquePaintEvent);
        reload();
    }

protected:
    void paintEvent(QPaintEvent *)
    {
        drawUi();
        QPainter p(this);
        p.fillRect(rect(), Qt::black);
        const int ox = (width() - KW) / 2, oy = (height() - KH) / 2;
        p.drawImage(ox, oy, m_ui);
        // the preview, scaled down from a real full-size render
        p.drawImage(QRect(ox + KPrevw.x, oy + KPrevw.y, KPrevw.w, KPrevw.h), m_shot.scaled(KPrevw.w, KPrevw.h, Qt::IgnoreAspectRatio, Qt::SmoothTransformation));
    }

    void mousePressEvent(QMouseEvent *e)
    {
        const int x = e->x() - (width() - KW) / 2, y = e->y() - (height() - KH) / 2;
        if (KExit.hit(x, y)) close();
        else if (KPrev.hit(x, y)) step(-1);
        else if (KNext.hit(x, y) || KPrevw.hit(x, y)) step(1);
        else if (KToggle.hit(x, y)) toggle();
    }

    void keyPressEvent(QKeyEvent *e)
    {
        switch (e->key()) {
        case Qt::Key_Left: step(-1); break;
        case Qt::Key_Right: step(1); break;
        case Qt::Key_Select: case Qt::Key_Return: case Qt::Key_Enter: toggle(); break;
        case Qt::Key_Escape: case Qt::Key_Back: case Qt::Key_Backspace: case Qt::Key_No: close(); break;
        default: QWidget::keyPressEvent(e);
        }
    }

private:
    void reload()
    {
        AoReadState(m_state);
        m_skin = m_state.iChosenSkin;
    }

    void step(int d)
    {
        AoReadState(m_state);           // Themes may have changed it meanwhile
        m_skin = (m_skin - 1 + d + AoSkinCount) % AoSkinCount + 1;
        // while on, the new skin is used at once; while off it is only remembered
        m_err = m_state.iActiveSkin ? AoTurnOn(m_skin) : AoSaveChosenSkin(m_skin);
        AoReadState(m_state);
        update();
    }

    void toggle()
    {
        AoReadState(m_state);
        m_err = m_state.iActiveSkin ? AoTurnOff() : AoTurnOn(m_skin);
        reload();
        update();
    }

    // ---- drawing (RGB565 buffer, same primitives as the sleeping screen)
    void canvas(AoCanvas &c)
    {
        c.buf = (ao_u16 *)m_ui.bits(); c.bw = KW; c.bh = KH; c.stride = m_ui.bytesPerLine() / 2; c.halo = 0;
        c.box.x0 = c.box.y0 = 0; c.box.x1 = c.box.y1 = -1;
        aoResolve(c, AoOrAuto);
    }

    static void frame(AoCanvas &c, const Rect &r, ao_u16 col)
    {
        aoLine(c, r.x, r.y, r.x + r.w - 1, r.y, 1, col, 0);
        aoLine(c, r.x, r.y + r.h - 1, r.x + r.w - 1, r.y + r.h - 1, 1, col, 0);
        aoLine(c, r.x, r.y, r.x, r.y + r.h - 1, 1, col, 0);
        aoLine(c, r.x + r.w - 1, r.y, r.x + r.w - 1, r.y + r.h - 1, 1, col, 0);
    }

    static void centered(AoCanvas &c, const char *s, int cx, int y, int cap, int track, ao_u16 col)
    {
        const int w = aoText(c, s, 0, 0, cap, track, 1, col, 0);
        aoText(c, s, cx - w / 2, y, cap, track, 1, col, 1);
    }

    static void arrow(AoCanvas &c, const Rect &r, int dir)
    {
        // solid pixel triangle pointing left (dir < 0) or right
        const int cx = r.x + r.w / 2, cy = r.y + r.h / 2;
        for (int i = 0; i <= 12; i++) {
            const int x = dir < 0 ? cx - 6 + i : cx + 6 - i;
            aoLine(c, x, cy - (12 - i), x, cy + (12 - i), 1, kAoWhite, 0);
        }
    }

    void drawUi()
    {
        std::memset(m_ui.bits(), 0, m_ui.byteCount());
        AoCanvas c;
        canvas(c);
        // header
        aoText(c, AO_TITLE, 16, 23, 18, 3, 2, kAoWhite, 1);
        frame(c, KExit, kAoWhite);
        centered(c, "EXIT", KExit.x + KExit.w / 2, KExit.y + 14, 13, 2, kAoWhite);
        // preview frame + arrows
        frame(c, mk(KPrevw.x - 2, KPrevw.y - 2, KPrevw.w + 4, KPrevw.h + 4), kAoGrey);
        frame(c, KPrev, kAoGrey); arrow(c, KPrev, -1);
        frame(c, KNext, kAoGrey); arrow(c, KNext, 1);
        // skin name
        centered(c, aoSkinName(m_skin), KW / 2, 410, 18, 3, kAoWhite);
        char line[48], num[8];
        line[0] = 0;
        aoCat(line, "SKIN ", sizeof(line)); aoItoa(m_skin, num, 1); aoCat(line, num, sizeof(line));
        aoCat(line, " OF ", sizeof(line)); aoItoa(AoSkinCount, num, 1); aoCat(line, num, sizeof(line));
        centered(c, line, KW / 2, 440, 10, 2, kAoGrey);
        // on / off
        const bool on = m_state.iActiveSkin != 0;
        frame(c, KToggle, on ? kAoViolet : kAoLime);
        frame(c, mk(KToggle.x + 1, KToggle.y + 1, KToggle.w - 2, KToggle.h - 2), on ? kAoViolet : kAoLime);
        centered(c, on ? "TURN OFF" : "TURN ON", KW / 2, KToggle.y + 19, 18, 3, kAoWhite);

        centered(c, on ? "ALWAYS ON IS ON" : "ALWAYS ON IS OFF", KW / 2, 548, 12, 2, on ? kAoLime : kAoGrey);
        centered(c, on ? "TURN OFF PUTS YOUR OLD SCREEN BACK" : "YOUR PHONE USES ITS OWN SCREEN", KW / 2, 572, 9, 2, kAoGrey);
        centered(c, "ALSO IN SETTINGS - THEMES", KW / 2, 590, 9, 2, kAoGrey);
        if (m_err) {
            line[0] = 0;
            aoCat(line, "COULD NOT SAVE - ERROR ", sizeof(line));
            aoItoa(m_err < 0 ? -m_err : m_err, num, 1);
            aoCat(line, m_err < 0 ? "-" : "", sizeof(line)); aoCat(line, num, sizeof(line));
            centered(c, line, KW / 2, 612, 10, 2, kAoViolet);
        }
        drawPreview();
    }

    void drawPreview()
    {
        AoState s;
        std::memset(&s, 0, sizeof(s));
        const QDateTime now = QDateTime::currentDateTime();
        s.hh = now.time().hour(); s.mm = now.time().minute();
        s.wday = now.date().dayOfWeek() - 1; s.day = now.date().day(); s.month = now.date().month();
        s.battPct = 85; s.charging = 0; s.skin = m_skin;
        s.minuteOfDay = 640; s.dayOfYear = 0;              // a fixed place for the block in the preview
        AoBox box;
        aoRender((ao_u16 *)m_shot.bits(), KW, KH, m_shot.bytesPerLine() / 2, AoOrAuto, s, &box);
    }

    QImage m_ui, m_shot;
    TAoState m_state;
    int m_skin;
    int m_err;
};

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    AoWidget w;
    w.setAttribute(Qt::WA_LockPortraitOrientation);
    w.showFullScreen();
    return app.exec();
}
