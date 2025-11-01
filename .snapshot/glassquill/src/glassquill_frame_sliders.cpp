#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <dwmapi.h>
#include <tchar.h>
#include <stdint.h>
#include <vector>
#include <string>
#include <algorithm>
#include <math.h>
#include <fstream>
#include <sstream>
#include <map>
#include <GL/gl.h>

#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "opengl32.lib")
#pragma comment(lib, "dwmapi.lib")

struct V2 { float x, y; };
static inline float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }

// Core system
static HINSTANCE gApp = nullptr;
static HWND      gWnd = nullptr;
static HDC       gDC  = nullptr;
static HGLRC     gRC  = nullptr;
static int       gW   = 1400;
static int       gH   = 900;
static bool      gRunning = true;

// Frame slider dimensions
static const int FRAME_SIZE = 40;
static RECT      gLeftFrame = { 0, 0, FRAME_SIZE, 0 };      // Text editor RGBA
static RECT      gRightFrame = { 0, 0, 0, 0 };              // Syntax highlighter RGBA
static RECT      gTopFrame = { 0, 0, 0, FRAME_SIZE };       // Experimental effects top
static RECT      gBottomFrame = { 0, 0, 0, 0 };             // Experimental effects bottom
static RECT      gEditorRect = { FRAME_SIZE, FRAME_SIZE, 0, 0 };

// Slider states
enum SliderType {
    SLIDER_TEXT_R = 0, SLIDER_TEXT_G = 1, SLIDER_TEXT_B = 2, SLIDER_TEXT_A = 3,
    SLIDER_SYNTAX_R = 4, SLIDER_SYNTAX_G = 5, SLIDER_SYNTAX_B = 6, SLIDER_SYNTAX_A = 7,
    SLIDER_GLOW = 8, SLIDER_DIAMONDS = 9, SLIDER_WATER = 10, SLIDER_JELLO = 11,
    SLIDER_TIEDYE = 12, SLIDER_COUNT = 13
};

static float     gSliderValues[SLIDER_COUNT] = {
    0.9f, 0.9f, 0.9f, 1.0f,    // Text RGBA
    0.7f, 0.8f, 0.9f, 0.8f,    // Syntax RGBA
    0.3f, 0.2f, 0.4f, 0.5f, 0.6f // Effects
};
static bool      gSliderDrag[SLIDER_COUNT] = {false};
static int       gActiveDrag = -1;

// Visual effects
static float     gEffectTime = 0.0f;
static bool      gChameleonEnabled = true;

// Text editor colors
static float     gTextR = 0.9f, gTextG = 0.9f, gTextB = 0.9f, gTextA = 1.0f;
static float     gSyntaxR = 0.7f, gSyntaxG = 0.8f, gSyntaxB = 0.9f, gSyntaxA = 0.8f;

// File type detection
enum FileType {
    FILE_UNKNOWN = 0, FILE_CPP = 1, FILE_GLSL_VERT = 2, 
    FILE_GLSL_FRAG = 3, FILE_HEADER = 4, FILE_TEXT = 5
};

// Text editor state
static std::wstring gBuffer;
static size_t    gCaret = 0;
static int       gScrollY = 0;
static DWORD     gStartTick = 0;
static FileType  gCurrentFileType = FILE_CPP;
static std::wstring gCurrentFilename = L"untitled.cpp";
static bool      gEditorFocus = false;

// Font system
static GLuint    gFontTex = 0;
static int       gGlyphW = 6;
static int       gGlyphH = 8;
static int       gAtlasCols = 16;
static int       gAtlasRows = 6;
static int       gAtlasW = 0;
static int       gAtlasH = 0;

static bool EnsureDDriveOnly() {
    wchar_t path[MAX_PATH] = {0};
    GetModuleFileNameW(nullptr, path, MAX_PATH);
    if (path[0] != L'D' || path[1] != L':') return false;
    return true;
}

static FileType DetectFileType(const std::wstring& filename) {
    std::wstring ext = filename.substr(filename.find_last_of(L".") + 1);
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
    
    if (ext == L"cpp" || ext == L"cc" || ext == L"cxx") return FILE_CPP;
    if (ext == L"vert" || ext == L"vertex") return FILE_GLSL_VERT;
    if (ext == L"frag" || ext == L"fragment") return FILE_GLSL_FRAG;
    if (ext == L"h" || ext == L"hpp" || ext == L"hxx") return FILE_HEADER;
    if (ext == L"txt" || ext == L"md") return FILE_TEXT;
    
    return FILE_UNKNOWN;
}

// HSV to RGB conversion
static void HSVtoRGB(float h, float s, float v, float& r, float& g, float& b) {
    int i = int(h * 6);
    float f = h * 6 - i;
    float p = v * (1 - s);
    float q = v * (1 - f * s);
    float t = v * (1 - (1 - f) * s);

    switch (i % 6) {
        case 0: r = v, g = t, b = p; break;
        case 1: r = q, g = v, b = p; break;
        case 2: r = p, g = v, b = t; break;
        case 3: r = p, g = q, b = v; break;
        case 4: r = t, g = p, b = v; break;
        case 5: r = v, g = p, b = q; break;
    }
}

static bool InitGL(HWND hWnd) {
    PIXELFORMATDESCRIPTOR pfd = {0};
    pfd.nSize = sizeof(pfd);
    pfd.nVersion = 1;
    pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pfd.iPixelType = PFD_TYPE_RGBA;
    pfd.cColorBits = 32;
    pfd.cAlphaBits = 8;
    pfd.cDepthBits = 0;
    pfd.iLayerType = PFD_MAIN_PLANE;

    gDC = GetDC(hWnd);
    if (!gDC) return false;

    int pf = ChoosePixelFormat(gDC, &pfd);
    if (!pf) return false;
    if (!SetPixelFormat(gDC, pf, &pfd)) return false;

    gRC = wglCreateContext(gDC);
    if (!gRC) return false;
    if (!wglMakeCurrent(gDC, gRC)) return false;

    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    
    return true;
}

static void Ortho2D(int w, int h) {
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, w, h, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

static const uint8_t FONT6x8[96][8] = {
    {0,0,0,0,0,0,0,0},{0x04,0x04,0x04,0x04,0x04,0,0x04,0},{0x0A,0x0A,0x0A,0,0,0,0,0},
    {0x0A,0x1F,0x0A,0x0A,0x1F,0x0A,0,0},{0x04,0x0F,0x14,0x0E,0x05,0x1E,0x04,0},
    {0x19,0x19,0x02,0x04,0x08,0x13,0x13,0},{0x0C,0x12,0x14,0x08,0x15,0x12,0x0D,0},
    {0x06,0x04,0x08,0,0,0,0,0},{0x06,0x08,0x10,0x10,0x10,0x08,0x06,0},
    {0x06,0x02,0x01,0x01,0x01,0x02,0x06,0},{0x00,0x04,0x15,0x0E,0x15,0x04,0x00,0},
    {0x00,0x04,0x04,0x1F,0x04,0x04,0x00,0},{0,0,0,0,0x06,0x04,0x08,0},
    {0,0,0,0x1F,0,0,0,0},{0,0,0,0,0,0x06,0x06,0},{0x01,0x02,0x04,0x08,0x10,0,0,0},
    {0x0E,0x11,0x13,0x15,0x19,0x11,0x0E,0},{0x04,0x0C,0x04,0x04,0x04,0x04,0x0E,0},
    {0x0E,0x11,0x01,0x06,0x08,0x10,0x1F,0},{0x1F,0x02,0x04,0x02,0x01,0x11,0x0E,0},
    {0x02,0x06,0x0A,0x12,0x1F,0x02,0x02,0},{0x1F,0x10,0x1E,0x01,0x01,0x11,0x0E,0},
    {0x06,0x08,0x10,0x1E,0x11,0x11,0x0E,0},{0x1F,0x01,0x02,0x04,0x08,0x08,0x08,0},
    {0x0E,0x11,0x11,0x0E,0x11,0x11,0x0E,0},{0x0E,0x11,0x11,0x0F,0x01,0x11,0x0E,0},
    {0,0x06,0x06,0,0x06,0x06,0,0},{0,0x06,0x06,0,0x06,0x04,0x08,0},
    {0x02,0x04,0x08,0x10,0x08,0x04,0x02,0},{0,0,0x1F,0,0x1F,0,0,0},
    {0x08,0x04,0x02,0x01,0x02,0x04,0x08,0},{0x0E,0x11,0x01,0x02,0x04,0,0x04,0},
    {0x0E,0x11,0x15,0x15,0x1D,0x10,0x0E,0},{0x0E,0x11,0x11,0x1F,0x11,0x11,0x11,0},
    {0x1E,0x11,0x11,0x1E,0x11,0x11,0x1E,0},{0x0E,0x11,0x10,0x10,0x10,0x11,0x0E,0},
    {0x1E,0x11,0x11,0x11,0x11,0x11,0x1E,0},{0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F,0},
    {0x1F,0x10,0x10,0x1E,0x10,0x10,0x10,0},{0x0F,0x10,0x10,0x17,0x11,0x11,0x0F,0},
    {0x11,0x11,0x11,0x1F,0x11,0x11,0x11,0},{0x0E,0x04,0x04,0x04,0x04,0x04,0x0E,0},
    {0x07,0x02,0x02,0x02,0x02,0x12,0x0C,0},{0x11,0x12,0x14,0x18,0x14,0x12,0x11,0},
    {0x10,0x10,0x10,0x10,0x10,0x10,0x1F,0},{0x11,0x1B,0x15,0x11,0x11,0x11,0x11,0},
    {0x11,0x19,0x15,0x13,0x11,0x11,0x11,0},{0x0E,0x11,0x11,0x11,0x11,0x11,0x0E,0},
    {0x1E,0x11,0x11,0x1E,0x10,0x10,0x10,0},{0x0E,0x11,0x11,0x11,0x15,0x12,0x0D,0},
    {0x1E,0x11,0x11,0x1E,0x14,0x12,0x11,0},{0x0F,0x10,0x10,0x0E,0x01,0x01,0x1E,0},
    {0x1F,0x04,0x04,0x04,0x04,0x04,0x04,0},{0x11,0x11,0x11,0x11,0x11,0x11,0x0E,0},
    {0x11,0x11,0x11,0x0A,0x0A,0x04,0x04,0},{0x11,0x11,0x11,0x15,0x15,0x1B,0x11,0},
    {0x11,0x11,0x0A,0x04,0x0A,0x11,0x11,0},{0x11,0x11,0x0A,0x04,0x04,0x04,0x04,0},
    {0x1F,0x01,0x02,0x04,0x08,0x10,0x1F,0},{0x0E,0x08,0x08,0x08,0x08,0x08,0x0E,0},
    {0x10,0x08,0x04,0x02,0x01,0,0,0},{0x0E,0x02,0x02,0x02,0x02,0x02,0x0E,0},
    {0x04,0x0A,0x11,0,0,0,0,0},{0,0,0,0,0,0,0x1F,0},{0x08,0x04,0,0,0,0,0,0},
    {0,0,0x0E,0x01,0x0F,0x11,0x0F,0},{0x10,0x10,0x1E,0x11,0x11,0x11,0x1E,0},
    {0,0,0x0E,0x10,0x10,0x10,0x0E,0},{0x01,0x01,0x0F,0x11,0x11,0x11,0x0F,0},
    {0,0,0x0E,0x11,0x1F,0x10,0x0E,0},{0x06,0x08,0x1E,0x08,0x08,0x08,0x08,0},
    {0,0,0x0F,0x11,0x11,0x0F,0x01,0x0E},{0x10,0x10,0x1E,0x11,0x11,0x11,0x11,0},
    {0x04,0,0x0C,0x04,0x04,0x04,0x0E,0},{0x02,0,0x06,0x02,0x02,0x12,0x0C,0},
    {0x10,0x10,0x12,0x14,0x18,0x14,0x12,0},{0x0C,0x04,0x04,0x04,0x04,0x04,0x0E,0},
    {0,0,0x1A,0x15,0x15,0x11,0x11,0},{0,0,0x1E,0x11,0x11,0x11,0x11,0},
    {0,0,0x0E,0x11,0x11,0x11,0x0E,0},{0,0,0x1E,0x11,0x11,0x1E,0x10,0x10},
    {0,0,0x0F,0x11,0x11,0x0F,0x01,0x01},{0,0,0x16,0x19,0x10,0x10,0x10,0},
    {0,0,0x0F,0x10,0x0E,0x01,0x1E,0},{0x08,0x08,0x1E,0x08,0x08,0x08,0x06,0},
    {0,0,0x11,0x11,0x11,0x11,0x0F,0},{0,0,0x11,0x11,0x0A,0x0A,0x04,0},
    {0,0,0x11,0x11,0x15,0x1B,0x11,0},{0,0,0x11,0x0A,0x04,0x0A,0x11,0},
    {0,0,0x11,0x11,0x0F,0x01,0x0E,0},{0,0,0x1F,0x02,0x04,0x08,0x1F,0},
    {0x06,0x08,0x08,0x10,0x08,0x08,0x06,0},{0x04,0x04,0x04,0x04,0x04,0x04,0x04,0},
    {0x0C,0x02,0x02,0x01,0x02,0x02,0x0C,0},{0x00,0x09,0x16,0,0,0,0,0},{0,0,0,0,0,0,0,0}
};

static void BuildAtlas() {
    gAtlasW = gAtlasCols * gGlyphW;
    gAtlasH = gAtlasRows * gGlyphH;
    std::vector<uint8_t> alpha(gAtlasW * gAtlasH, 0);

    for (int gi = 0; gi < 96; ++gi) {
        int c = gi % gAtlasCols;
        int r = gi / gAtlasCols;
        int ox = c * gGlyphW;
        int oy = r * gGlyphH;

        for (int y = 0; y < gGlyphH; ++y) {
            uint8_t row = FONT6x8[gi][y];
            for (int x = 0; x < gGlyphW; ++x) {
                bool on = (row >> x) & 1;
                int px = ox + x;
                int py = oy + y;
                alpha[py * gAtlasW + px] = on ? 255 : 0;
            }
        }
    }

    if (!gFontTex) glGenTextures(1, &gFontTex);
    glBindTexture(GL_TEXTURE_2D, gFontTex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_ALPHA, gAtlasW, gAtlasH, 0, GL_ALPHA, GL_UNSIGNED_BYTE, alpha.data());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
}

static void DrawRect(float x0, float y0, float x1, float y1, float r, float g, float b, float a) {
    glDisable(GL_TEXTURE_2D);
    glColor4f(r, g, b, a);
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(x0, y0);
    glVertex2f(x1, y0);
    glVertex2f(x1, y1);
    glVertex2f(x0, y1);
    glEnd();
}

static void DrawCircle(float cx, float cy, float radius, float r, float g, float b, float a) {
    glDisable(GL_TEXTURE_2D);
    glColor4f(r, g, b, a);
    glBegin(GL_TRIANGLE_FAN);
    for (int i = 0; i <= 48; ++i) {
        float t = 6.2831853f * (float)i / 48.0f;
        glVertex2f(cx + radius * cosf(t), cy + radius * sinf(t));
    }
    glEnd();
}

// Experimental visual effects
static void DrawGlowEffect(float x0, float y0, float x1, float y1, float intensity) {
    for (int layer = 0; layer < 5; ++layer) {
        float alpha = intensity * (1.0f - layer * 0.2f) * 0.3f;
        float expand = layer * 2.0f;
        float hue = fmodf(gEffectTime * 0.5f + layer * 0.2f, 1.0f);
        float r, g, b;
        HSVtoRGB(hue, 0.8f, 1.0f, r, g, b);
        DrawRect(x0 - expand, y0 - expand, x1 + expand, y1 + expand, r, g, b, alpha);
    }
}

static void DrawDiamondPattern(float x0, float y0, float x1, float y1, float intensity) {
    int diamonds = (int)(intensity * 10) + 2;
    float size = (x1 - x0) / diamonds;
    
    for (int i = 0; i < diamonds; ++i) {
        for (int j = 0; j < diamonds; ++j) {
            float cx = x0 + i * size + size * 0.5f;
            float cy = y0 + j * size + size * 0.5f;
            float phase = gEffectTime * 2.0f + (i + j) * 0.3f;
            float brightness = 0.5f + 0.5f * sinf(phase);
            float hue = fmodf((i + j) * 0.1f + gEffectTime * 0.2f, 1.0f);
            float r, g, b;
            HSVtoRGB(hue, 0.7f, brightness, r, g, b);
            
            // Draw diamond shape
            glDisable(GL_TEXTURE_2D);
            glColor4f(r, g, b, intensity * 0.6f);
            glBegin(GL_TRIANGLE_FAN);
            glVertex2f(cx, cy - size * 0.4f);
            glVertex2f(cx + size * 0.4f, cy);
            glVertex2f(cx, cy + size * 0.4f);
            glVertex2f(cx - size * 0.4f, cy);
            glEnd();
        }
    }
}

static void DrawWaterEffect(float x0, float y0, float x1, float y1, float intensity) {
    int waves = 20;
    float waveHeight = intensity * 10.0f;
    
    for (int wave = 0; wave < waves; ++wave) {
        glDisable(GL_TEXTURE_2D);
        glColor4f(0.2f, 0.6f + intensity * 0.4f, 1.0f, intensity * 0.3f);
        glBegin(GL_TRIANGLE_STRIP);
        
        for (float x = x0; x <= x1; x += 2.0f) {
            float phase = gEffectTime * 3.0f + x * 0.02f + wave * 0.5f;
            float y_offset = sinf(phase) * waveHeight;
            float y_base = y0 + (y1 - y0) * wave / (float)waves;
            
            glVertex2f(x, y_base + y_offset);
            glVertex2f(x, y_base + y_offset + 2.0f);
        }
        glEnd();
    }
}

static void DrawJelloEffect(float x0, float y0, float x1, float y1, float intensity) {
    int segments = 15;
    float segW = (x1 - x0) / segments;
    float segH = (y1 - y0) / segments;
    
    for (int i = 0; i < segments; ++i) {
        for (int j = 0; j < segments; ++j) {
            float phase = gEffectTime * 4.0f + i * 0.3f + j * 0.4f;
            float wobble = intensity * 3.0f * sinf(phase);
            
            float sx = x0 + i * segW + wobble;
            float sy = y0 + j * segH + wobble * 0.5f;
            float ex = sx + segW;
            float ey = sy + segH;
            
            float hue = fmodf(phase * 0.1f, 1.0f);
            float r, g, b;
            HSVtoRGB(hue, 0.6f, 0.8f, r, g, b);
            
            DrawRect(sx, sy, ex, ey, r, g, b, intensity * 0.4f);
        }
    }
}

static void DrawTieDyeEffect(float x0, float y0, float x1, float y1, float intensity) {
    int spirals = (int)(intensity * 5) + 3;
    
    for (int s = 0; s < spirals; ++s) {
        float cx = x0 + (x1 - x0) * (s + 1) / (spirals + 1);
        float cy = y0 + (y1 - y0) * ((s % 2) ? 0.3f : 0.7f);
        
        for (int ring = 0; ring < 8; ++ring) {
            float radius = ring * intensity * 8.0f + 5.0f;
            float phase = gEffectTime * 2.0f + s * 1.2f + ring * 0.5f;
            float hue = fmodf(phase * 0.3f + ring * 0.2f, 1.0f);
            float r, g, b;
            HSVtoRGB(hue, 0.9f, 1.0f, r, g, b);
            
            DrawCircle(cx, cy, radius, r, g, b, intensity * (1.0f - ring * 0.1f) * 0.2f);
        }
    }
}

static void DrawVerticalSlider(float x, float y0, float y1, float value, float r, float g, float b, const wchar_t* label) {
    // Track
    DrawRect(x - 2, y0, x + 2, y1, 0.2f, 0.2f, 0.2f, 0.8f);
    
    // Fill
    float fillHeight = (y1 - y0) * value;
    DrawRect(x - 2, y1 - fillHeight, x + 2, y1, r, g, b, 0.7f);
    
    // Knob
    float knobY = y1 - fillHeight;
    DrawCircle(x, knobY, 6.0f, 0.9f, 0.95f, 1.0f, 0.9f);
    DrawCircle(x, knobY, 3.0f, r, g, b, 1.0f);
    
    // Label (rotated for vertical)
    // For now, draw horizontally at bottom
    DrawText(label, x - 15, y1 + 5, 1.5f, false);
}

static void DrawHorizontalSlider(float x0, float x1, float y, float value, float r, float g, float b, const wchar_t* label) {
    // Track
    DrawRect(x0, y - 2, x1, y + 2, 0.2f, 0.2f, 0.2f, 0.8f);
    
    // Fill
    float fillWidth = (x1 - x0) * value;
    DrawRect(x0, y - 2, x0 + fillWidth, y + 2, r, g, b, 0.7f);
    
    // Knob
    float knobX = x0 + fillWidth;
    DrawCircle(knobX, y, 6.0f, 0.9f, 0.95f, 1.0f, 0.9f);
    DrawCircle(knobX, y, 3.0f, r, g, b, 1.0f);
    
    // Label
    DrawText(label, x0, y - 15, 1.5f, false);
}

static void DrawGlyph(int code, float x, float y, float scale, float r, float g, float b, float a, bool useChameleon = false) {
    if (code < 32 || code > 127) code = 32;
    int gi = code - 32;
    int col = gi % gAtlasCols;
    int row = gi / gAtlasCols;

    float u0 = (float)(col * gGlyphW) / (float)gAtlasW;
    float v0 = (float)(row * gGlyphH) / (float)gAtlasH;
    float u1 = (float)((col + 1) * gGlyphW) / (float)gAtlasW;
    float v1 = (float)((row + 1) * gGlyphH) / (float)gAtlasH;

    float w = gGlyphW * scale;
    float h = gGlyphH * scale;

    // Apply syntax highlighting multiplier
    float finalR = r * gSyntaxR;
    float finalG = g * gSyntaxG;
    float finalB = b * gSyntaxB;
    float finalA = a * gSyntaxA;

    // Chameleon effect
    if (useChameleon && gChameleonEnabled) {
        float hue = fmodf(gEffectTime * 0.3f + (x + y) * 0.01f, 1.0f);
        float sat = 0.8f + 0.2f * sinf(gEffectTime * 2.0f + x * 0.05f);
        float val = 0.9f + 0.1f * sinf(gEffectTime * 3.0f + y * 0.03f);
        
        HSVtoRGB(hue, sat, val, finalR, finalG, finalB);
        
        // Add glow
        float glow = 1.0f + 0.3f * sinf(gEffectTime * 4.0f + sqrtf(x*x + y*y) * 0.02f);
        finalR *= glow;
        finalG *= glow;
        finalB *= glow;
        
        finalR = clampf(finalR, 0.0f, 1.0f);
        finalG = clampf(finalG, 0.0f, 1.0f);
        finalB = clampf(finalB, 0.0f, 1.0f);
    } else {
        // Apply text editor RGBA
        finalR = r * gTextR;
        finalG = g * gTextG;
        finalB = b * gTextB;
        finalA = a * gTextA;
    }

    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, gFontTex);
    glColor4f(finalR, finalG, finalB, finalA);
    glBegin(GL_TRIANGLE_FAN);
    glTexCoord2f(u0, v0); glVertex2f(x,     y);
    glTexCoord2f(u1, v0); glVertex2f(x + w, y);
    glTexCoord2f(u1, v1); glVertex2f(x + w, y + h);
    glTexCoord2f(u0, v1); glVertex2f(x,     y + h);
    glEnd();
    glDisable(GL_TEXTURE_2D);
}

static void DrawText(const std::wstring& s, float x, float y, float scale, bool useChameleon = false, int wrapW = -1) {
    float advance = (gGlyphW + 1) * scale;
    float lineH = (gGlyphH + 2) * scale;
    float cx = x, cy = y;
    
    for (size_t i = 0; i < s.length(); ++i) {
        wchar_t wc = s[i];
        
        if (wc == L'\n') {
            cx = x;
            cy += lineH;
            continue;
        }
        if (wrapW > 0 && cx + advance > x + wrapW) {
            cx = x;
            cy += lineH;
        }
        
        DrawGlyph((int)wc, cx, cy, scale, 0.9f, 0.9f, 0.9f, 1.0f, useChameleon);
        cx += advance;
    }
}

static bool PtInRectI(const RECT& r, int x, int y) {
    return x >= r.left && x < r.right && y >= r.top && y < r.bottom;
}

static void UpdateLayout() {
    gLeftFrame = { 0, 0, FRAME_SIZE, gH };
    gRightFrame = { gW - FRAME_SIZE, 0, gW, gH };
    gTopFrame = { 0, 0, gW, FRAME_SIZE };
    gBottomFrame = { 0, gH - FRAME_SIZE, gW, gH };
    gEditorRect = { FRAME_SIZE, FRAME_SIZE, gW - FRAME_SIZE, gH - FRAME_SIZE };
    
    // Update slider values to colors
    gTextR = gSliderValues[SLIDER_TEXT_R];
    gTextG = gSliderValues[SLIDER_TEXT_G];
    gTextB = gSliderValues[SLIDER_TEXT_B];
    gTextA = gSliderValues[SLIDER_TEXT_A];
    
    gSyntaxR = gSliderValues[SLIDER_SYNTAX_R];
    gSyntaxG = gSliderValues[SLIDER_SYNTAX_G];
    gSyntaxB = gSliderValues[SLIDER_SYNTAX_B];
    gSyntaxA = gSliderValues[SLIDER_SYNTAX_A];
}

static void Render() {
    gEffectTime = (GetTickCount() - gStartTick) / 1000.0f;
    
    Ortho2D(gW, gH);
    glClearColor(0, 0, 0, 0);
    glClear(GL_COLOR_BUFFER_BIT);

    UpdateLayout();

    // Draw experimental effects on top/bottom bars
    if (gSliderValues[SLIDER_GLOW] > 0.01f) {
        DrawGlowEffect((float)gTopFrame.left, (float)gTopFrame.top, (float)gTopFrame.right, (float)gTopFrame.bottom, gSliderValues[SLIDER_GLOW]);
        DrawGlowEffect((float)gBottomFrame.left, (float)gBottomFrame.top, (float)gBottomFrame.right, (float)gBottomFrame.bottom, gSliderValues[SLIDER_GLOW]);
    }
    
    if (gSliderValues[SLIDER_DIAMONDS] > 0.01f) {
        DrawDiamondPattern((float)gTopFrame.left, (float)gTopFrame.top, (float)gTopFrame.right, (float)gTopFrame.bottom, gSliderValues[SLIDER_DIAMONDS]);
        DrawDiamondPattern((float)gBottomFrame.left, (float)gBottomFrame.top, (float)gBottomFrame.right, (float)gBottomFrame.bottom, gSliderValues[SLIDER_DIAMONDS]);
    }
    
    if (gSliderValues[SLIDER_WATER] > 0.01f) {
        DrawWaterEffect((float)gTopFrame.left, (float)gTopFrame.top, (float)gTopFrame.right, (float)gTopFrame.bottom, gSliderValues[SLIDER_WATER]);
        DrawWaterEffect((float)gBottomFrame.left, (float)gBottomFrame.top, (float)gBottomFrame.right, (float)gBottomFrame.bottom, gSliderValues[SLIDER_WATER]);
    }
    
    if (gSliderValues[SLIDER_JELLO] > 0.01f) {
        DrawJelloEffect((float)gTopFrame.left, (float)gTopFrame.top, (float)gTopFrame.right, (float)gTopFrame.bottom, gSliderValues[SLIDER_JELLO]);
        DrawJelloEffect((float)gBottomFrame.left, (float)gBottomFrame.top, (float)gBottomFrame.right, (float)gBottomFrame.bottom, gSliderValues[SLIDER_JELLO]);
    }
    
    if (gSliderValues[SLIDER_TIEDYE] > 0.01f) {
        DrawTieDyeEffect((float)gTopFrame.left, (float)gTopFrame.top, (float)gTopFrame.right, (float)gTopFrame.bottom, gSliderValues[SLIDER_TIEDYE]);
        DrawTieDyeEffect((float)gBottomFrame.left, (float)gBottomFrame.top, (float)gBottomFrame.right, (float)gBottomFrame.bottom, gSliderValues[SLIDER_TIEDYE]);
    }

    // Draw frame backgrounds
    DrawRect((float)gLeftFrame.left, (float)gLeftFrame.top, (float)gLeftFrame.right, (float)gLeftFrame.bottom, 0.1f, 0.12f, 0.15f, 0.9f);
    DrawRect((float)gRightFrame.left, (float)gRightFrame.top, (float)gRightFrame.right, (float)gRightFrame.bottom, 0.15f, 0.1f, 0.12f, 0.9f);
    DrawRect((float)gTopFrame.left, (float)gTopFrame.top, (float)gTopFrame.right, (float)gTopFrame.bottom, 0.08f, 0.08f, 0.08f, 0.7f);
    DrawRect((float)gBottomFrame.left, (float)gBottomFrame.top, (float)gBottomFrame.right, (float)gBottomFrame.bottom, 0.08f, 0.08f, 0.08f, 0.7f);

    // Left frame - Text editor RGBA sliders
    float leftY = gLeftFrame.top + 60;
    float sliderHeight = (gLeftFrame.bottom - leftY - 60) / 4;
    DrawVerticalSlider(20, leftY, leftY + sliderHeight, gSliderValues[SLIDER_TEXT_R], 0.8f, 0.2f, 0.2f, L"R");
    DrawVerticalSlider(20, leftY + sliderHeight, leftY + 2 * sliderHeight, gSliderValues[SLIDER_TEXT_G], 0.2f, 0.8f, 0.2f, L"G");
    DrawVerticalSlider(20, leftY + 2 * sliderHeight, leftY + 3 * sliderHeight, gSliderValues[SLIDER_TEXT_B], 0.2f, 0.2f, 0.8f, L"B");
    DrawVerticalSlider(20, leftY + 3 * sliderHeight, leftY + 4 * sliderHeight, gSliderValues[SLIDER_TEXT_A], 0.6f, 0.6f, 0.6f, L"A");
    
    DrawText(L"TEXT", 5, 10, 2.0f, false);
    DrawText(L"RGBA", 5, 30, 2.0f, false);

    // Right frame - Syntax highlighter RGBA sliders
    float rightX = gRightFrame.left + 20;
    DrawVerticalSlider(rightX, leftY, leftY + sliderHeight, gSliderValues[SLIDER_SYNTAX_R], 0.8f, 0.4f, 0.4f, L"R");
    DrawVerticalSlider(rightX, leftY + sliderHeight, leftY + 2 * sliderHeight, gSliderValues[SLIDER_SYNTAX_G], 0.4f, 0.8f, 0.4f, L"G");
    DrawVerticalSlider(rightX, leftY + 2 * sliderHeight, leftY + 3 * sliderHeight, gSliderValues[SLIDER_SYNTAX_B], 0.4f, 0.4f, 0.8f, L"B");
    DrawVerticalSlider(rightX, leftY + 3 * sliderHeight, leftY + 4 * sliderHeight, gSliderValues[SLIDER_SYNTAX_A], 0.7f, 0.7f, 0.7f, L"A");
    
    DrawText(L"SYNTAX", gRightFrame.left + 2, 10, 2.0f, false);
    DrawText(L"RGBA", gRightFrame.left + 5, 30, 2.0f, false);

    // Top frame - Experimental effect sliders
    float topY = 20;
    float sliderWidth = (gTopFrame.right - 100) / 5;
    DrawHorizontalSlider(50, 50 + sliderWidth, topY, gSliderValues[SLIDER_GLOW], 1.0f, 0.8f, 0.2f, L"Glow");
    DrawHorizontalSlider(60 + sliderWidth, 60 + 2 * sliderWidth, topY, gSliderValues[SLIDER_DIAMONDS], 0.8f, 0.2f, 1.0f, L"Diamonds");
    DrawHorizontalSlider(70 + 2 * sliderWidth, 70 + 3 * sliderWidth, topY, gSliderValues[SLIDER_WATER], 0.2f, 0.6f, 1.0f, L"Water");
    DrawHorizontalSlider(80 + 3 * sliderWidth, 80 + 4 * sliderWidth, topY, gSliderValues[SLIDER_JELLO], 0.6f, 1.0f, 0.4f, L"Jello");
    DrawHorizontalSlider(90 + 4 * sliderWidth, 90 + 5 * sliderWidth, topY, gSliderValues[SLIDER_TIEDYE], 1.0f, 0.4f, 0.8f, L"TieDye");

    // Editor area
    DrawRect((float)gEditorRect.left, (float)gEditorRect.top, (float)gEditorRect.right, (float)gEditorRect.bottom, 0.03f, 0.03f, 0.05f, 0.95f);

    // Line numbers
    DrawRect((float)gEditorRect.left, (float)gEditorRect.top, (float)gEditorRect.left + 50, (float)gEditorRect.bottom, 0.05f, 0.05f, 0.08f, 0.95f);

    // Content
    float contentY = (float)gEditorRect.top + 10 - gScrollY;
    
    // Line numbers
    for (int line = 0; line < 40; ++line) {
        wchar_t lineNum[8];
        swprintf_s(lineNum, L"%d", line + 1);
        DrawText(lineNum, (float)gEditorRect.left + 5, contentY + line * 20, 1.8f, false);
    }

    // Main text
    DrawText(gBuffer, (float)gEditorRect.left + 60, contentY, 2.2f, gChameleonEnabled, gEditorRect.right - gEditorRect.left - 80);

    // Caret
    DWORD ticks = GetTickCount() - gStartTick;
    bool caretVis = ((ticks / 500) % 2) == 0 && gEditorFocus;
    if (caretVis) {
        float scale = 2.2f;
        float advance = (gGlyphW + 1) * scale;
        float lineH = (gGlyphH + 2) * scale;
        float x0 = (float)gEditorRect.left + 60;
        float y0 = contentY;
        float cx = x0, cy = y0;
        
        // Calculate caret position
        size_t idx = 0;
        for (; idx < gCaret && idx < gBuffer.size(); ++idx) {
            wchar_t ch = gBuffer[idx];
            if (ch == L'\n') {
                cx = x0;
                cy += lineH;
            } else {
                cx += advance;
            }
        }
        DrawRect(cx, cy, cx + 2.0f, cy + lineH, gTextR, gTextG, gTextB, gTextA);
    }

    SwapBuffers(gDC);
}

static LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_SIZE: {
        gW = LOWORD(lParam);
        gH = HIWORD(lParam);
        return 0;
    }
    case WM_LBUTTONDOWN: {
        int mx = GET_X_LPARAM(lParam);
        int my = GET_Y_LPARAM(lParam);
        
        // Check all sliders
        float leftY = gLeftFrame.top + 60;
        float sliderHeight = (gLeftFrame.bottom - leftY - 60) / 4;
        
        // Left frame sliders (Text RGBA)
        for (int i = 0; i < 4; ++i) {
            if (mx >= 14 && mx <= 26 && my >= leftY + i * sliderHeight && my <= leftY + (i + 1) * sliderHeight) {
                gActiveDrag = SLIDER_TEXT_R + i;
                gSliderDrag[gActiveDrag] = true;
                SetCapture(hWnd);
                
                float t = 1.0f - (my - (leftY + i * sliderHeight)) / sliderHeight;
                gSliderValues[gActiveDrag] = clampf(t, 0.0f, 1.0f);
                return 0;
            }
        }
        
        // Right frame sliders (Syntax RGBA)
        float rightX = gRightFrame.left + 20;
        for (int i = 0; i < 4; ++i) {
            if (mx >= rightX - 6 && mx <= rightX + 6 && my >= leftY + i * sliderHeight && my <= leftY + (i + 1) * sliderHeight) {
                gActiveDrag = SLIDER_SYNTAX_R + i;
                gSliderDrag[gActiveDrag] = true;
                SetCapture(hWnd);
                
                float t = 1.0f - (my - (leftY + i * sliderHeight)) / sliderHeight;
                gSliderValues[gActiveDrag] = clampf(t, 0.0f, 1.0f);
                return 0;
            }
        }
        
        // Top frame sliders (Effects)
        float topY = 20;
        float sliderWidth = (gTopFrame.right - 100) / 5;
        for (int i = 0; i < 5; ++i) {
            float x0 = 50 + i * (sliderWidth + 10);
            float x1 = x0 + sliderWidth;
            if (mx >= x0 && mx <= x1 && my >= topY - 6 && my <= topY + 6) {
                gActiveDrag = SLIDER_GLOW + i;
                gSliderDrag[gActiveDrag] = true;
                SetCapture(hWnd);
                
                float t = (mx - x0) / sliderWidth;
                gSliderValues[gActiveDrag] = clampf(t, 0.0f, 1.0f);
                return 0;
            }
        }
        
        // Editor area
        if (PtInRectI(gEditorRect, mx, my)) {
            gEditorFocus = true;
            gCaret = gBuffer.size();
        } else {
            gEditorFocus = false;
        }
        return 0;
    }
    case WM_MOUSEMOVE: {
        if (gActiveDrag >= 0) {
            int mx = GET_X_LPARAM(lParam);
            int my = GET_Y_LPARAM(lParam);
            
            if (gActiveDrag >= SLIDER_TEXT_R && gActiveDrag <= SLIDER_SYNTAX_A) {
                // Vertical sliders
                float leftY = gLeftFrame.top + 60;
                float sliderHeight = (gLeftFrame.bottom - leftY - 60) / 4;
                int sliderIndex = gActiveDrag % 4;
                
                float t = 1.0f - (my - (leftY + sliderIndex * sliderHeight)) / sliderHeight;
                gSliderValues[gActiveDrag] = clampf(t, 0.0f, 1.0f);
            } else {
                // Horizontal sliders
                float sliderWidth = (gTopFrame.right - 100) / 5;
                int effectIndex = gActiveDrag - SLIDER_GLOW;
                float x0 = 50 + effectIndex * (sliderWidth + 10);
                
                float t = (mx - x0) / sliderWidth;
                gSliderValues[gActiveDrag] = clampf(t, 0.0f, 1.0f);
            }
        }
        return 0;
    }
    case WM_LBUTTONUP: {
        if (gActiveDrag >= 0) {
            gSliderDrag[gActiveDrag] = false;
            gActiveDrag = -1;
            ReleaseCapture();
        }
        return 0;
    }
    case WM_KEYDOWN: {
        if (wParam == VK_ESCAPE) {
            PostQuitMessage(0);
            return 0;
        }
        if (wParam == VK_F4) {
            gChameleonEnabled = !gChameleonEnabled;
            return 0;
        }
        
        if (!gEditorFocus) return 0;
        
        if (wParam == VK_BACK) {
            if (gCaret > 0 && !gBuffer.empty()) {
                gBuffer.erase(gBuffer.begin() + (gCaret - 1));
                --gCaret;
            }
            return 0;
        }
        if (wParam == VK_LEFT && gCaret > 0) {
            --gCaret;
            return 0;
        }
        if (wParam == VK_RIGHT && gCaret < gBuffer.size()) {
            ++gCaret;
            return 0;
        }
        return 0;
    }
    case WM_CHAR: {
        if (!gEditorFocus) return 0;
        wchar_t ch = (wchar_t)wParam;
        if (ch >= 32 && ch < 127) {
            gBuffer.insert(gBuffer.begin() + gCaret, ch);
            ++gCaret;
        } else if (ch == L'\r') {
            gBuffer.insert(gBuffer.begin() + gCaret, L'\n');
            ++gCaret;
        }
        return 0;
    }
    case WM_MOUSEWHEEL: {
        int delta = GET_WHEEL_DELTA_WPARAM(wParam);
        gScrollY -= delta / 4;
        if (gScrollY < 0) gScrollY = 0;
        return 0;
    }
    case WM_ERASEBKGND:
        return 1;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    default:
        return DefWindowProcW(hWnd, msg, wParam, lParam);
    }
}

int APIENTRY wWinMain(HINSTANCE hInst, HINSTANCE, LPWSTR, int) {
    if (!EnsureDDriveOnly()) {
        MessageBoxW(nullptr, L"GlassQuill Frame Slider IDE must run from D:\\", L"D: only", MB_OK | MB_ICONWARNING);
        return 1;
    }
    
    gApp = hInst;
    gStartTick = GetTickCount();
    
    WNDCLASSEXW wc = { sizeof(WNDCLASSEXW) };
    wc.style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = gApp;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.lpszClassName = L"GlassQuillFrameSliders";
    RegisterClassExW(&wc);
    
    DWORD ex = WS_EX_LAYERED;
    DWORD st = WS_OVERLAPPEDWINDOW;
    RECT r = { 0,0,gW,gH };
    AdjustWindowRectEx(&r, st, FALSE, ex);
    
    gWnd = CreateWindowExW(ex, wc.lpszClassName, L"GlassQuill Frame Slider IDE", st,
                           50, 50, r.right - r.left, r.bottom - r.top,
                           NULL, NULL, gApp, NULL);
    if (!gWnd) return 2;
    
    MARGINS m = { -1 };
    DwmExtendFrameIntoClientArea(gWnd, &m);
    
    if (!InitGL(gWnd)) return 3;
    
    ShowWindow(gWnd, SW_SHOW);
    UpdateWindow(gWnd);
    
    BuildAtlas();
    
    // Initialize with sample code
    gBuffer = L"// GlassQuill Frame Slider IDE!\n// Left frame = Text editor RGBA\n// Right frame = Syntax highlighter RGBA\n// Top/Bottom = Experimental effects\n\n#include <iostream>\n\nint main() {\n    // Adjust the frame sliders to customize!\n    std::cout << \"Hello, slider world!\" << std::endl;\n    return 0;\n}";
    gCaret = gBuffer.size();
    gEditorFocus = true;
    
    MSG msg;
    while (gRunning) {
        while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) { gRunning = false; break; }
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        Render();
        Sleep(1);
    }
    
    if (gRC) { wglMakeCurrent(NULL, NULL); wglDeleteContext(gRC); gRC = NULL; }
    if (gDC) { ReleaseDC(gWnd, gDC); gDC = NULL; }
    if (gFontTex) { glDeleteTextures(1, &gFontTex); gFontTex = 0; }
    return 0;
}