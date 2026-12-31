#include "stdafx.h"
#include "ui/BuffBar.h"
#include "net/Protocol/GameServerProtocol.h"
#include "render/Gfx.h"
#include "platform/Text.h"
#include "ui/MoveList.h"
#include "platform/ITimer.h"
#include "assets/text/ClientText.h"
#include "app/core/Window.h"
#include "app/core/Font.h"
#include "ui/PanelAnchor.h"
#include <SDL3/SDL.h>
#include <cstring>

CBuffBar gBuffBar;

namespace {
// Íconos del atlas de skills (bitmap 298): 8 columnas de celdas de 32x36,
// como los dibuja sub_4BB940. En la barra van más chicos, a la izquierda en la
// altura del contador de FPS (F12), cerca del borde de arriba.
constexpr int CellW = 32, CellH = 36;
constexpr int IconW = 16, IconH = 18, Gap = 2, BarY = 10, BarX = 110;

void DrawSkillIcon(int skill, float x, float y)
{
    const int index = skill - 1;
    const float u = (float)((index % 8) * CellW) / 256.0f;
    const float v = (float)((index / 8) * CellH) / 256.0f;
    GL_DrawTexture(298, x, y, (float)IconW, (float)IconH, u, v,
                   (float)CellW / 256.0f, (float)(CellH - 1) / 256.0f, 1, 1);
}

void FormatTime(unsigned long seconds, char* out, size_t size)
{
    if (seconds >= 3600)
        Platform::TextFormatSecure(out, size, "%lu:%02lu:%02lu", seconds / 3600, seconds / 60 % 60, seconds % 60);
    else
        Platform::TextFormatSecure(out, size, "%lu:%02lu", seconds / 60, seconds % 60);
}

// Lo que mejora cada efecto (índices de Effect.txt del server).
ClientTextId BonusText(int effect)
{
    switch (effect) {
        case 1: return ClientTextId::BuffDamage;
        case 2: return ClientTextId::BuffDefense;
        case 4: return ClientTextId::BuffDamageReduction;
        case 8: return ClientTextId::BuffMaxLife;
        default: return ClientTextId::Count;
    }
}

// Mu Bronx: iconos clicables del panel/site y de misiones, arriba a la
// izquierda. Abren el panel en el navegador del sistema (red Radmin).
constexpr int PanelIconW = 46, PanelIconH = 40, PanelIconGap = 4, PanelIconY = 6;
constexpr const char* kPanelUrl = "http://26.164.243.32:8091/";
constexpr const char* kMissionsUrl = "http://26.164.243.32:8091/#sec-missoes";

int PanelIconsX()
{
    return gWindow.PanelOrigin(Ui::WindowLeft) + 6;
}

bool InsidePanelIcon(int x, int y, int iconX)
{
    return x >= iconX && x < iconX + PanelIconW &&
           y >= PanelIconY && y < PanelIconY + PanelIconH;
}

void PanelIconLabel(int x, int y, int width, const char* text)
{
    gFont.SelectFont(gFont.GetTextDC(), gFont.GetFont(FONT_NORMAL));
    SIZE size = {};
    gFont.MeasureText(gFont.GetTextDC(), text, Platform::TextLength(text), &size);
    const int cy = y - ((480 * size.cy / (int)gWindow.GetHeight()) >> 1);
    RenderText(x, cy, const_cast<char*>(text),
               width * (int)gWindow.GetWidth() / 640, 1, nullptr);
}

void DrawPanelIcon(int x, const char* glyph, const char* label, const char* url)
{
    const bool over = InsidePanelIcon((int)MouseX, (int)MouseY, x);
    EnableAlphaTest(true);
    Gfx::Color4f(0.0f, 0.0f, 0.0f, 0.78f);
    GL_DrawRect((float)x, (float)PanelIconY, (float)PanelIconW, (float)PanelIconH);
    Gfx::Color4f(over ? 1.0f : 0.8f, over ? 0.8f : 0.6f, 0.4f, 0.95f);
    GL_DrawRect((float)x, (float)PanelIconY, (float)PanelIconW, 1.0f);
    GL_DrawRect((float)x, (float)(PanelIconY + PanelIconH - 1), (float)PanelIconW, 1.0f);
    GL_DrawRect((float)x, (float)PanelIconY, 1.0f, (float)PanelIconH);
    GL_DrawRect((float)(x + PanelIconW - 1), (float)PanelIconY, 1.0f, (float)PanelIconH);
    Gfx::Color4f(1.0f, 1.0f, 1.0f, 1.0f);
    PanelIconLabel(x, PanelIconY + 13, PanelIconW, glyph);
    PanelIconLabel(x, PanelIconY + PanelIconH - 8, PanelIconW, label);
    gFont.SelectFont(gFont.GetTextDC(), gFont.GetFont(FONT_NORMAL));
    if (over && MouseLButton && MouseLButtonPush) {
        SDL_OpenURL(url);
        MouseLButtonPush = 0;
        MouseUpdateTime = 0;
        MouseUpdateTimeMax = 6;
        PlayBuffer(25, 0, 0);
    }
}
}

int CBuffBar::TotalBonus(int effect) const
{
    int total = 0;
    for (int i = 0; i < m_Count; ++i) {
        const Buff& buff = m_Buffs[i];
        if (buff.effect != effect) continue;
        if (buff.seconds != 0 && Remaining(buff) == 0) continue;
        total += buff.value[0];
    }
    return total;
}

void CBuffBar::Receive(const unsigned char* packet, int size)
{
    if (size < (int)sizeof(Proto::PMSG_EFFECT_INFO_SEND)) return;
    Proto::PMSG_EFFECT_INFO_SEND msg;
    std::memcpy(&msg, packet, sizeof(msg));
    int slot = 0;
    while (slot < m_Count && m_Buffs[slot].effect != msg.effect) ++slot;
    if (!msg.state) {
        if (slot == m_Count) return;
        for (int i = slot + 1; i < m_Count; ++i) m_Buffs[i - 1] = m_Buffs[i];
        --m_Count;
        return;
    }
    if (slot == m_Count) {
        if (m_Count == MaxBuffs) return;
        ++m_Count;
    }
    Buff& buff = m_Buffs[slot];
    buff = Buff{};
    buff.effect = msg.effect;
    buff.skill = msg.skill;
    buff.seconds = msg.time;
    buff.receivedAt = Platform::GetTimer().Ticks();
    std::memcpy(buff.value, msg.value, sizeof(buff.value));
    std::memcpy(buff.caster, msg.caster, sizeof(msg.caster));
    std::memcpy(buff.name, msg.name, sizeof(msg.name));
}

void CBuffBar::Clear()
{
    m_Count = 0;
}

unsigned long CBuffBar::Remaining(const Buff& buff) const
{
    const unsigned long elapsed = (Platform::GetTimer().Ticks() - buff.receivedAt) / 1000;
    return elapsed < buff.seconds ? buff.seconds - elapsed : 0;
}

bool CBuffBar::ContainsPanelIcons(int x, int y) const
{
    if (SceneFlag != 5) return false;
    const int baseX = PanelIconsX();
    return InsidePanelIcon(x, y, baseX) ||
           InsidePanelIcon(x, y, baseX + PanelIconW + PanelIconGap);
}

void CBuffBar::Render()
{
    if (SceneFlag != 5) return;
    // Mu Bronx: iconos del panel y de misiones, siempre visibles en el juego.
    {
        const int baseX = PanelIconsX();
        DrawPanelIcon(baseX, u8"\U0001F6D2", "Painel", kPanelUrl);
        DrawPanelIcon(baseX + PanelIconW + PanelIconGap, u8"\U0001F3AF",
                      "Miss\xC3\xB5" "es", kMissionsUrl);
    }
    if (m_Count == 0) return;
    int visible = 0;
    for (int i = 0; i < m_Count; ++i)
        if (!m_Buffs[i].seconds || Remaining(m_Buffs[i])) ++visible;
    if (!visible) return;

    int x = gWindow.PanelOrigin(Ui::WindowLeft) + BarX;
    const Buff* hovered = nullptr;
    int hoveredX = 0;
    Gfx::Color4f(1.0f, 1.0f, 1.0f, 1.0f);
    for (int i = 0; i < m_Count; ++i) {
        const Buff& buff = m_Buffs[i];
        const unsigned long left = Remaining(buff);
        if (buff.seconds && !left) continue;
        // Los últimos 10 segundos el ícono parpadea, como aviso.
        const bool blink = buff.seconds && left <= 10 && (Platform::GetTimer().Ticks() / 250) % 2;
        Gfx::Color4f(1.0f, 1.0f, 1.0f, blink ? 0.4f : 1.0f);
        if (buff.skill > 0 && buff.skill < 256)
            DrawSkillIcon(buff.skill, (float)x, (float)BarY);
        else {
            Gfx::Color4f(0.2f, 0.2f, 0.2f, 0.8f);
            GL_DrawRect((float)x, (float)BarY, (float)IconW, (float)IconH);
        }
        if (MouseX >= (DWORD)x && MouseX < (DWORD)(x + IconW) && MouseY >= (DWORD)BarY && MouseY < (DWORD)(BarY + IconH)) {
            hovered = &buff;
            hoveredX = x;
        }
        x += IconW + Gap;
    }
    Gfx::Color4f(1.0f, 1.0f, 1.0f, 1.0f);
    // Con el menú M abierto los íconos quedan debajo: sin tooltip.
    if (hovered && !gMoveList.IsOpen()) RenderTooltip(*hovered, hoveredX + IconW / 2, BarY + IconH + 4);
}

void CBuffBar::RenderTooltip(const Buff& buff, int x, int y) const
{
    char* line = TextList;
    int count = 0;
    auto add = [&](int color, int bold, const char* text) {
        Platform::TextFormatSecure(line + count * 100, 100, "%s", text);
        TextListColor[count] = color;
        TextBold[count] = bold;
        ++count;
    };
    // El nombre del skill sale del catálogo (traducido); si no hay skill, el
    // que manda el server en el buff.
    char name[256] = {};   // GetSkillInformation copia hasta 256
    if (buff.skill > 0 && buff.skill < 256) {
        int mana = 0, distance = 0, skillMana = 0;
        GetSkillInformation(buff.skill, 1, name, &mana, &distance, &skillMana);
    }
    if (!name[0]) Platform::TextFormatSecure(name, sizeof(name), "%s", buff.name);
    add(1, 1, name);

    char text[100];
    const ClientTextId bonus = BonusText(buff.effect);
    if (bonus != ClientTextId::Count) {
        Platform::TextFormatSecure(text, sizeof(text), gClientText.Get(bonus), (int)buff.value[0]);
        add(0, 0, text);
    }
    if (buff.seconds) {
        char time[16];
        FormatTime(Remaining(buff), time, sizeof(time));
        Platform::TextFormatSecure(text, sizeof(text), gClientText.Get(ClientTextId::BuffTimeLeft), time);
        add(0, 0, text);
    }
    if (buff.caster[0]) {
        Platform::TextFormatSecure(text, sizeof(text), gClientText.Get(ClientTextId::BuffCaster), buff.caster);
        add(3, 0, text);
    }
    CharMenu_RenderTextList(x, y, count, 0, 1, 1);
}
