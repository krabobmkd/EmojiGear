/*
 * testogles2christmas.c - UTF-8 text and color emojis in OpenGL ES textures.
 *
 * Shows URPArgbDrawTextUTF8() (utf8rastport.library 7): the text is drawn in
 * the program's own memory, in the byte order of GL_RGBA textures, then given
 * to ogles2.library. No RastPort is involved. Four textures are made:
 *
 *   card      opaque picture, with half transparent emojis and text on it
 *   letters   a title on a transparent image, one color per letter;
 *             each letter is then a separate dancing quad
 *   sprites   emojis in 64x64 cells: the dancers and the snow
 *   counter   time left until Christmas, drawn again each second
 *
 * Needs a PiStorm + Raspberry Pi 4 with ogles2.library 1.3, a 32-bit screen,
 * and NotoColorEmoji32.ttf in Fonts:. The first start compiles the shaders,
 * which needs LIBS:v3dglslc.
 *
 * Usage (FreeType needs more than the default stack):
 *   stack 65536
 *   testogles2christmas [font.ttf]
 *
 * Close the window, press Esc or Ctrl-C to quit.
 *
 * Build: see CMakeLists.txt. The ogles2 SDK gives <proto/ogles2.h> and
 * libogles2.a; its doc explains the compiler options.
 */

#include <exec/types.h>
#include <exec/memory.h>
#include <exec/tasks.h>
#include <devices/timer.h>
#include <dos/dos.h>
#include <intuition/intuition.h>

#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/timer.h>
#include <proto/ogles2.h>

#include <libraries/utf8rastport.h>
#include <proto/utf8rastport.h>

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "testogles2christmas_shaders.h"

#define PI          3.14159265f
#define MIN_STACK   32768

struct IntuitionBase *IntuitionBase = NULL;
struct Library       *URPBase       = NULL;
struct Device        *TimerBase     = NULL;

/* UTF-8 bytes of the emojis, so that this file stays plain ASCII. */
#define E_TREE      "\xF0\x9F\x8E\x84"
#define E_SANTA     "\xF0\x9F\x8E\x85"
#define E_MRSCLAUS  "\xF0\x9F\xA4\xB6"
#define E_DEER      "\xF0\x9F\xA6\x8C"
#define E_SNOWMAN   "\xE2\x9B\x84"
#define E_GIFT      "\xF0\x9F\x8E\x81"
#define E_STAR      "\xF0\x9F\x8C\x9F"
#define E_BELL      "\xF0\x9F\x94\x94"
#define E_SNOW      "\xE2\x9D\x84"
#define E_SPARKLES  "\xE2\x9C\xA8"
#define E_COOKIE    "\xF0\x9F\x8D\xAA"
#define E_SOCKS     "\xF0\x9F\xA7\xA6"


/* =========================================================================
 * Textures made of text
 * ========================================================================= */

struct TextTexture {
    UBYTE          *pixels;   /* width * height * 4, R,G,B,A */
    struct URPImage image;    /* the same pixels, as utf8rastport wants them */
    GLuint          name;
};

/* Allocates a transparent image, and the GL texture that will receive it. */
static BOOL tt_create(struct TextTexture *tt, ULONG width, ULONG height)
{
    tt->pixels = (UBYTE *)AllocVec(width * height * 4, MEMF_ANY | MEMF_CLEAR);
    if (!tt->pixels) {
        puts("ERROR: not enough memory for a texture");
        return FALSE;
    }
    tt->image.argb        = tt->pixels;
    tt->image.width       = width;
    tt->image.height      = height;
    tt->image.bytesPerRow = 0;               /* 0: rows follow each other */
    tt->image.flags       = URPIMF_RGBA;     /* same bytes as GL_RGBA */

    glGenTextures(1, &tt->name);
    glBindTexture(GL_TEXTURE_2D, tt->name);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    return TRUE;
}

/* Gives the image to OpenGL.
 *
 * URPArgbDrawTextUTF8() leaves colors that are not multiplied by their alpha.
 * They could be used as they are, with
 *     glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
 * but texture filtering and mipmaps would then mix the black of the empty
 * pixels in the edges. Multiplied ("premultiplied") colors don't have this
 * problem; they are drawn with
 *     glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
 * The image can't be drawn to any more after this, until it is cleared. */
static void tt_upload(struct TextTexture *tt)
{
    UBYTE *p = tt->pixels;
    ULONG  n = tt->image.width * tt->image.height;

    for (; n > 0; n--, p += 4) {
        UWORD a = p[3];
        if (a == 255) continue;
        p[0] = (UBYTE)((UWORD)(p[0] * a) / 255);
        p[1] = (UBYTE)((UWORD)(p[1] * a) / 255);
        p[2] = (UBYTE)((UWORD)(p[2] * a) / 255);
    }
    glBindTexture(GL_TEXTURE_2D, tt->name);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, tt->image.width, tt->image.height,
                    GL_RGBA, GL_UNSIGNED_BYTE, tt->pixels);
    glGenerateMipmap(GL_TEXTURE_2D);
}

/* Once uploaded, OpenGL has its own copy. */
static void tt_free_pixels(struct TextTexture *tt)
{
    FreeVec(tt->pixels);
    tt->pixels = NULL;
}

/* Draws text centered on cx, cy. argb is 0xAARRGGBB: AA is the opacity of
 * everything, emojis included, and must not be 0. */
static void tt_text(struct TextTexture *tt, struct URPDrawContext *dc,
                    WORD cx, WORD cy, const char *utf8, ULONG argb)
{
    struct URPTextMetric m;
    struct URPTextPos    pos;

    URPDC_TextSizeUTF8(dc, (STRPTR)utf8, -1, &m);
    pos.x = cx - m.width / 2;
    pos.y = cy - m.height / 2 + m.baseY;     /* y is the baseline */
    URPDC_SetDrawColor(dc, argb, 0);
    URPArgbDrawTextUTF8(&tt->image, dc, &pos, (STRPTR)utf8, -1);
}

/* The same, with a soft shadow: just black text with some transparency. */
static void tt_text_shadow(struct TextTexture *tt, struct URPDrawContext *dc,
                           WORD cx, WORD cy, const char *utf8, ULONG argb)
{
    tt_text(tt, dc, cx + 2, cy + 2, utf8, 0x70000000);
    tt_text(tt, dc, cx, cy, utf8, argb);
}


/* --- card: an opaque picture --- */

#define CARD_W  512
#define CARD_H  256

static void draw_card(struct TextTexture *tt, struct URPDrawContext *dc)
{
    UBYTE *p = tt->pixels;
    WORD   x, y, i;

    /* Red paper, darker at the bottom, with a golden border. */
    for (y = 0; y < CARD_H; y++)
        for (x = 0; x < CARD_W; x++, p += 4) {
            BOOL gold = (x >= 8 && x < CARD_W - 8 && y >= 8 && y < CARD_H - 8) &&
                       !(x >= 12 && x < CARD_W - 12 && y >= 12 && y < CARD_H - 12);
            p[0] = gold ? 240 : 190 - y / 3;
            p[1] = gold ? 200 : 24 - y / 16;
            p[2] = gold ? 90  : 40 - y / 12;
            p[3] = 255;
        }

    /* Watermark: big emojis, mostly transparent. */
    URPDC_ChangeFontsSize(dc, 96, ~0UL);
    for (i = 0; i < 4; i++)
        tt_text(tt, dc, 76 + i * 120, (i & 1) ? 176 : 80,
                (i & 1) ? E_SNOW : E_TREE, 0x38FFFFFF);

    URPDC_ChangeFontsSize(dc, 34, ~0UL);
    tt_text_shadow(tt, dc, CARD_W / 2, 46,
                   E_BELL " Joyeux No\xC3\xABl " E_BELL, 0xFFFFD860);
    URPDC_ChangeFontsSize(dc, 25, ~0UL);
    tt_text_shadow(tt, dc, CARD_W / 2,  94, "Frohe Weihnachten", 0xFFFFFFFF);
    tt_text_shadow(tt, dc, CARD_W / 2, 130, "\xC2\xA1" "Feliz Navidad!", 0xFFA8F0A0);
    tt_text_shadow(tt, dc, CARD_W / 2, 166, "Weso\xC5\x82ych \xC5\x9Awi\xC4\x85t", 0xFFFFFFFF);
    /* Alpha 0xB0: this line lets the paper and the watermark through. */
    tt_text(tt, dc, CARD_W / 2, 210,
            E_COOKIE " to all Amiga friends " E_SOCKS, 0xB0FFE8C0);
}


/* --- letters: a title, cut in letters --- */

#define LETTERS_W   512
#define LETTERS_H   64
#define MAX_LETTERS 32

static const char TITLE[] = E_SANTA " Merry Christmas! " E_TREE;

struct Letter { WORD x0, x1; };     /* its part of the texture */

static struct Letter letters[MAX_LETTERS];
static WORD          numLetters, titleWidth;

static void draw_letters(struct TextTexture *tt, struct URPDrawContext *dc)
{
    static const ULONG colors[4] = { 0xFFFF5048, 0xFFFFD860, 0xFF70E070, 0xFFFFFFFF };
    struct URPTextMetric m;
    struct URPTextPos    pos;
    const char          *c = TITLE;

    URPDC_ChangeFontsSize(dc, 40, ~0UL);
    URPDC_TextSizeUTF8(dc, (STRPTR)TITLE, -1, &m);
    pos.x = 2;
    pos.y = (LETTERS_H - m.height) / 2 + m.baseY;
    titleWidth = m.width;

    /* One character per call. The call moves pos.x to the next character,
     * which also tells where to cut the texture. */
    for (numLetters = 0; *c && numLetters < MAX_LETTERS; numLetters++) {
        letters[numLetters].x0 = pos.x;
        URPDC_SetDrawColor(dc, colors[numLetters & 3], 0);
        URPArgbDrawTextUTF8(&tt->image, dc, &pos, (STRPTR)c, 1);
        letters[numLetters].x1 = pos.x;
        do c++; while ((*c & 0xC0) == 0x80);    /* next UTF-8 character */
    }
}


/* --- sprites: an emoji in each cell --- */

#define SPRITES_SIZE 256
#define CELL         64
#define CELLS_X      (SPRITES_SIZE / CELL)

#define NUM_DANCERS  8
enum { SPR_SNOW = NUM_DANCERS, SPR_SPARKLES, SPR_COUNT };

static const char * const spriteText[SPR_COUNT] = {
    E_SANTA, E_TREE, E_DEER, E_GIFT, E_MRSCLAUS, E_SNOWMAN, E_BELL, E_STAR,
    E_SNOW, E_SPARKLES
};

static void draw_sprites(struct TextTexture *tt, struct URPDrawContext *dc)
{
    WORD i;
    /* Smaller than the cell: the empty border keeps texture filtering and
     * mipmaps from showing a bit of the neighbour. */
    URPDC_ChangeFontsSize(dc, 44, ~0UL);
    for (i = 0; i < SPR_COUNT; i++)
        tt_text(tt, dc, (i % CELLS_X) * CELL + CELL / 2,
                        (i / CELLS_X) * CELL + CELL / 2, spriteText[i], 0xFFFFFFFF);
}


/* --- counter: drawn again while the program runs --- */

#define COUNTER_W 512
#define COUNTER_H 64

/* Seconds until December 25th, 0 on that day. now is in seconds since
 * January 1st 1978, the Amiga's local time. */
static ULONG seconds_to_christmas(ULONG now)
{
    ULONG day = now / 86400, year = 1978, length, christmas;

    for (;;) {
        BOOL leap = (year & 3) == 0;                /* right until 2099 */
        length    = leap ? 366 : 365;
        christmas = leap ? 359 : 358;               /* January 1st is 0 */
        if (day < length) break;
        day -= length;
        year++;
    }
    if (day == christmas) return 0;
    if (day > christmas)                            /* next year's */
        christmas = length + (((year + 1) & 3) == 0 ? 359 : 358);
    return (christmas - day) * 86400 - now % 86400;
}

static void draw_counter(struct TextTexture *tt, struct URPDrawContext *dc, ULONG now)
{
    ULONG left = seconds_to_christmas(now);
    char  text[96];

    if (left)
        sprintf(text, E_GIFT " %lu days %02lu:%02lu:%02lu " E_GIFT,
                (unsigned long)(left / 86400), (unsigned long)(left / 3600 % 24),
                (unsigned long)(left / 60 % 60), (unsigned long)(left % 60));
    else
        strcpy(text, E_GIFT " It's Christmas! " E_GIFT);

    memset(tt->pixels, 0, COUNTER_W * COUNTER_H * 4);     /* transparent */
    tt_text_shadow(tt, dc, COUNTER_W / 2, COUNTER_H / 2, text, 0xFFE8F4FF);
}


/* =========================================================================
 * Geometry: everything is made of quads, rebuilt for each frame in one
 * vertex buffer, and drawn with one call per layer.
 * ========================================================================= */

#define MAX_QUADS   256
#define MAX_LAYERS  8
#define NUM_FLAKES  60

struct Vertex { GLfloat x, y, w, s, t, alpha; };
struct TexLayer { GLuint texture; WORD first, count; };

static struct Vertex vertices[MAX_QUADS * 4];
static GLushort      indices[MAX_QUADS * 6];
static struct TexLayer layers[MAX_LAYERS];
static WORD          numQuads, numLayers;

/* The quads added next use this texture, over the previous layers. */
static void begin_layer(const struct TextTexture *tt)
{
    layers[numLayers].texture = tt->name;
    layers[numLayers].first   = numQuads;
    layers[numLayers].count   = 0;
    numLayers++;
}

static void set_vertex(struct Vertex *v, float x, float y, float w,
                       float s, float t, float alpha)
{
    v->x = x;  v->y = y;  v->w = w;
    v->s = s;  v->t = t;  v->alpha = alpha;
}

/* Part s0,t0..s1,t1 of the texture, centered on x,y at distance w, turned by
 * roll in the screen plane, and by yaw around its own vertical axis.
 * The first row of the image is t = 0: the top of the quad. */
static void add_quad(float x, float y, float w, float halfW, float halfH,
                     float roll, float yaw,
                     float s0, float t0, float s1, float t1, float alpha)
{
    struct Vertex *v = &vertices[numQuads * 4];
    float c = cosf(roll), s = sinf(roll);
    float wx = halfW * cosf(yaw), dw = 0.5f * halfW * sinf(yaw);

    if (numQuads >= MAX_QUADS) return;
    set_vertex(v + 0, x - wx * c - halfH * s, y - wx * s + halfH * c, w - dw, s0, t0, alpha);
    set_vertex(v + 1, x + wx * c - halfH * s, y + wx * s + halfH * c, w + dw, s1, t0, alpha);
    set_vertex(v + 2, x + wx * c + halfH * s, y + wx * s - halfH * c, w + dw, s1, t1, alpha);
    set_vertex(v + 3, x - wx * c + halfH * s, y - wx * s - halfH * c, w - dw, s0, t1, alpha);
    numQuads++;
    layers[numLayers - 1].count++;
}

static void add_sprite(int sprite, float x, float y, float w, float halfW,
                       float halfH, float roll, float alpha)
{
    const float cell = (float)CELL / SPRITES_SIZE;
    float s = (sprite % CELLS_X) * cell, t = (sprite / CELLS_X) * cell;
    add_quad(x, y, w, halfW, halfH, roll, 0.0f, s, t, s + cell, t + cell, alpha);
}

/* Flakes number first, first + step...: x, y, size and speed come from the
 * number, so there is nothing to store. */
static void add_snow(float time, int first, int step)
{
    int i;
    for (i = first; i < NUM_FLAKES; i += step) {
        float size  = 0.02f + 0.004f * (i * 7 % 11);
        float fall  = time * (0.10f + 3.0f * size) + i * 0.377f;
        float y     = 1.1f - 2.2f * (fall - floorf(fall));
        float x     = -1.6f + 3.2f * ((i * 37 % NUM_FLAKES) / (float)NUM_FLAKES)
                      + 0.06f * sinf(time * 1.3f + i);
        BOOL  spark = (i % 9) == 0;
        add_sprite(spark ? SPR_SPARKLES : SPR_SNOW, x, y, 1.0f, size, size,
                   time * ((i & 1) ? 0.7f : -0.5f) + i,
                   spark ? 0.5f + 0.5f * sinf(time * 5.0f + i) : 0.35f + 10.0f * size);
    }
}

/* The dancers turn around the card, jumping on the beat. Only the ones
 * behind the card, or only the ones in front. */
static void add_dancers(float time, float beat, BOOL front)
{
    int i;
    for (i = 0; i < NUM_DANCERS; i++) {
        float a      = time * 0.5f + i * (2.0f * PI / NUM_DANCERS);
        float jump   = fabsf(sinf(beat * PI + (i & 1) * 0.5f * PI));
        float squash = 0.18f * (1.0f - jump) * (1.0f - jump);
        if ((cosf(a) > 0.0f) != front) continue;
        add_sprite(i, 1.02f * sinf(a), -0.36f + 0.16f * jump - 0.15f * squash,
                   1.0f - 0.3f * cosf(a),
                   0.17f * (1.0f + squash), 0.17f * (1.0f - squash),
                   0.25f * sinf(beat * PI + i), 1.0f);
    }
}

static void add_letters(float beat)
{
    float scale = 2.3f / titleWidth;        /* units per texture pixel */
    float left  = letters[0].x0 + titleWidth * 0.5f;
    int   i;
    for (i = 0; i < numLetters; i++) {
        const struct Letter *l = &letters[i];
        float x = ((l->x0 + l->x1) * 0.5f - left) * scale;
        add_quad(x, 0.76f + 0.06f * sinf(beat * PI - i * 0.6f), 1.0f,
                 (l->x1 - l->x0) * 0.5f * scale, LETTERS_H * 0.5f * scale,
                 0.18f * sinf(beat * PI * 0.5f + i), 0.0f,
                 (float)l->x0 / LETTERS_W, 0.0f, (float)l->x1 / LETTERS_W, 1.0f, 1.0f);
    }
}


/* =========================================================================
 * OpenGL ES set up
 * ========================================================================= */

enum { ATTR_POSITION, ATTR_TEXCOORD, ATTR_ALPHA };

static GLuint compile_shader(GLenum type, const char *source)
{
    GLuint shader = glCreateShader(type);
    GLint  ok = 0;
    glShaderSource(shader, 1, &source, NULL);
    glCompileShader(shader);
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[512] = "";
        glGetShaderInfoLog(shader, sizeof(log), NULL, log);
        printf("shader: %s\n", log);
    }
    return shader;
}

static GLuint create_program(void)
{
    GLuint vs = compile_shader(GL_VERTEX_SHADER, christmas_vs);
    GLuint fs = compile_shader(GL_FRAGMENT_SHADER, christmas_fs);
    GLuint program = glCreateProgram();
    GLint  ok = 0;

    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glBindAttribLocation(program, ATTR_POSITION, "a_position");
    glBindAttribLocation(program, ATTR_TEXCOORD, "a_texcoord");
    glBindAttribLocation(program, ATTR_ALPHA,    "a_alpha");
    glLinkProgram(program);
    glDeleteShader(vs);
    glDeleteShader(fs);
    glGetProgramiv(program, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[512] = "";
        glGetProgramInfoLog(program, sizeof(log), NULL, log);
        printf("ERROR: link: %s\n", log);
        glDeleteProgram(program);
        return 0;
    }
    return program;
}

static void create_buffers(GLuint *buffers)
{
    int i;
    for (i = 0; i < MAX_QUADS; i++) {       /* two triangles per quad */
        indices[i * 6 + 0] = i * 4 + 0;
        indices[i * 6 + 1] = i * 4 + 1;
        indices[i * 6 + 2] = i * 4 + 2;
        indices[i * 6 + 3] = i * 4 + 0;
        indices[i * 6 + 4] = i * 4 + 2;
        indices[i * 6 + 5] = i * 4 + 3;
    }
    glGenBuffers(2, buffers);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, buffers[1]);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, buffers[0]);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), NULL, GL_DYNAMIC_DRAW);
    glVertexAttribPointer(ATTR_POSITION, 3, GL_FLOAT, GL_FALSE,
                          sizeof(struct Vertex), (const void *)0);
    glVertexAttribPointer(ATTR_TEXCOORD, 2, GL_FLOAT, GL_FALSE,
                          sizeof(struct Vertex), (const void *)(3 * sizeof(GLfloat)));
    glVertexAttribPointer(ATTR_ALPHA, 1, GL_FLOAT, GL_FALSE,
                          sizeof(struct Vertex), (const void *)(5 * sizeof(GLfloat)));
    glEnableVertexAttribArray(ATTR_POSITION);
    glEnableVertexAttribArray(ATTR_TEXCOORD);
    glEnableVertexAttribArray(ATTR_ALPHA);
}

/* Keeps a 4:3 area visible, whatever the shape of the window. */
static void set_view(GLint scaleLocation, ULONG width, ULONG height)
{
    float aspect = height ? (float)width / height : 1.0f;
    float y = aspect < 4.0f / 3.0f ? aspect * 0.75f : 1.0f;
    glViewport(0, 0, width, height);
    glUniform2f(scaleLocation, y / aspect, y);
}


/* =========================================================================
 * main
 * ========================================================================= */

enum { TEX_CARD, TEX_LETTERS, TEX_SPRITES, TEX_COUNTER, TEX_COUNT };

static void draw_frame(const struct TextTexture *tex, float time)
{
    float beat = time * 2.0f;       /* 120 per minute */
    int   i;

    numQuads = numLayers = 0;
    begin_layer(&tex[TEX_SPRITES]);
    add_snow(time, 0, 2);
    add_dancers(time, beat, FALSE);
    begin_layer(&tex[TEX_CARD]);
    add_quad(0.0f, 0.16f + 0.02f * sinf(beat * PI), 1.0f, 0.74f, 0.37f,
             0.05f * sinf(beat * PI * 0.5f), 0.6f * sinf(time * 0.8f),
             0.0f, 0.0f, 1.0f, 1.0f, 1.0f);
    begin_layer(&tex[TEX_SPRITES]);
    add_dancers(time, beat, TRUE);
    begin_layer(&tex[TEX_LETTERS]);
    add_letters(beat);
    begin_layer(&tex[TEX_COUNTER]);
    add_quad(0.0f, -0.87f, 1.0f, 0.88f, 0.11f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f);
    begin_layer(&tex[TEX_SPRITES]);
    add_snow(time, 1, 2);

    glBufferSubData(GL_ARRAY_BUFFER, 0, numQuads * 4 * sizeof(struct Vertex), vertices);
    glClear(GL_COLOR_BUFFER_BIT);
    for (i = 0; i < numLayers; i++) {
        glBindTexture(GL_TEXTURE_2D, layers[i].texture);
        glDrawElements(GL_TRIANGLES, layers[i].count * 6, GL_UNSIGNED_SHORT,
                       (const void *)(layers[i].first * 6 * sizeof(GLushort)));
    }
    aglSwapBuffers();
}

/* FALSE when the user wants to quit. */
static BOOL handle_events(struct Window *win, BOOL *resized)
{
    struct IntuiMessage *msg;
    BOOL running = TRUE;

    if (SetSignal(0, SIGBREAKF_CTRL_C) & SIGBREAKF_CTRL_C)
        running = FALSE;
    while ((msg = (struct IntuiMessage *)GetMsg(win->UserPort)) != NULL) {
        if (msg->Class == IDCMP_CLOSEWINDOW ||
            (msg->Class == IDCMP_VANILLAKEY && msg->Code == 27))
            running = FALSE;
        if (msg->Class == IDCMP_NEWSIZE)
            *resized = TRUE;
        ReplyMsg((struct Message *)msg);
    }
    return running;
}

int main(int argc, char *argv[])
{
    const char *fontPath = argc > 1 ? argv[1] : "LiberationSans-Regular.ttf";
    static struct timerequest timerReq;
    static struct TextTexture tex[TEX_COUNT];
    struct Task           *me = FindTask(NULL);
    struct Window         *win = NULL;
    struct URPDrawContext *dc = NULL;
    void                  *ctx = NULL;
    struct TimeVal         now;
    GLuint  program = 0, buffers[2] = { 0, 0 };
    GLint   scaleLocation;
    ULONG   err = 0, width = 0, height = 0, startSecs, shownSecs;
    BOOL    resized = FALSE;
    int     i, rc = 20;

    if ((ULONG)me->tc_SPUpper - (ULONG)me->tc_SPLower < MIN_STACK) {
        puts("ERROR: stack too small, type \"stack 65536\" first");
        return 20;
    }

    /* --- open libraries --- */
    IntuitionBase = (struct IntuitionBase *)OpenLibrary((STRPTR)"intuition.library", 39);
    if (!IntuitionBase) {
        puts("ERROR: cannot open intuition.library v39+");
        goto cleanup;
    }
    /* URPArgbDrawTextUTF8() appeared in version 7. */
    URPBase = OpenLibrary((STRPTR)"utf8rastport.library", 7);
    if (!URPBase) {
        puts("ERROR: cannot open utf8rastport.library v7+");
        goto cleanup;
    }
    /* Only for GetSysTime(): no request is ever sent. */
    if (OpenDevice((STRPTR)TIMERNAME, UNIT_VBLANK, (struct IORequest *)&timerReq, 0) != 0) {
        puts("ERROR: cannot open timer.device");
        goto cleanup;
    }
    TimerBase = timerReq.tr_node.io_Device;
    if (!OGLES2Open()) {
        puts("ERROR: cannot open ogles2.library 1.3+");
        goto cleanup;
    }

    /* --- fonts: the first one that has a character is used for it --- */
    dc = URPDC_Create(NULL);
    if (!dc) {
        puts("ERROR: URPDC_Create() failed");
        goto cleanup;
    }
    /* Smooth text, and emojis nicely scaled from the size the font has. */
    URPDC_SetPreferenceFlags(dc, URP_PREF_ANTIALIAS | URP_PREF_HIGHFILTERING);
    if (!URPDC_AddFont(dc, (STRPTR)fontPath, 32, 0)) {
        printf("ERROR: cannot load font '%s'\n", fontPath);
        goto cleanup;
    }
    if (!URPDC_AddFont(dc, (STRPTR)"NotoColorEmoji32.ttf", 32, 0)) {
        puts("ERROR: cannot load font 'NotoColorEmoji32.ttf'");
        goto cleanup;
    }

    /* --- window and OpenGL context --- */
    win = OpenWindowTags(NULL,
        WA_Title,       (ULONG)"utf8rastport + ogles2: Merry Christmas!",
        WA_InnerWidth,  640,
        WA_InnerHeight, 480,
        WA_MinWidth,    160,
        WA_MinHeight,   120,
        WA_MaxWidth,    ~0UL,
        WA_MaxHeight,   ~0UL,
        WA_Flags,       WFLG_CLOSEGADGET | WFLG_DRAGBAR | WFLG_DEPTHGADGET |
                        WFLG_SIZEGADGET | WFLG_SIZEBBOTTOM | WFLG_ACTIVATE,
        WA_IDCMP,       IDCMP_CLOSEWINDOW | IDCMP_VANILLAKEY | IDCMP_NEWSIZE,
        TAG_DONE);
    if (!win) {
        puts("ERROR: cannot open window");
        goto cleanup;
    }
    ctx = aglCreateContextTags2(&err,
        OGLES2_CCT_WINDOW,     (ULONG)win,
        OGLES2_CCT_DEPTH,      0,
        OGLES2_CCT_STENCIL,    0,
        OGLES2_CCT_VSYNC,      TRUE,
        OGLES2_CCT_GET_WIDTH,  (ULONG)&width,
        OGLES2_CCT_GET_HEIGHT, (ULONG)&height,
        TAG_DONE);
    if (!ctx) {
        printf("ERROR: no OpenGL context (error %lu). Is the screen 32-bit?\n",
               (unsigned long)err);
        goto cleanup;
    }
    aglMakeCurrent(ctx);
    program = create_program();
    if (!program) goto cleanup;
    glUseProgram(program);
    glUniform1i(glGetUniformLocation(program, "u_tex"), 0);
    scaleLocation = glGetUniformLocation(program, "u_scale");
    create_buffers(buffers);

    /* --- draw the text, give it to OpenGL --- */
    if (!tt_create(&tex[TEX_CARD],    CARD_W, CARD_H) ||
        !tt_create(&tex[TEX_LETTERS], LETTERS_W, LETTERS_H) ||
        !tt_create(&tex[TEX_SPRITES], SPRITES_SIZE, SPRITES_SIZE) ||
        !tt_create(&tex[TEX_COUNTER], COUNTER_W, COUNTER_H))
        goto cleanup;
    draw_card(&tex[TEX_CARD], dc);
    draw_letters(&tex[TEX_LETTERS], dc);
    draw_sprites(&tex[TEX_SPRITES], dc);
    for (i = 0; i < TEX_COUNTER; i++) {
        tt_upload(&tex[i]);
        tt_free_pixels(&tex[i]);
    }
    URPDC_ChangeFontsSize(dc, 36, ~0UL);        /* kept for the counter */

    /* --- dance --- */
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);    /* see tt_upload() */
    glClearColor(0.03f, 0.07f, 0.20f, 1.0f);
    set_view(scaleLocation, width, height);

    GetSysTime((TimeVal_Type *)&now);
    startSecs = now.tv_secs;
    shownSecs = 0;
    while (handle_events(win, &resized)) {
        if (resized) {
            aglSetParamsTags2(OGLES2_CCT_WINDOW,     (ULONG)win,
                              OGLES2_CCT_GET_WIDTH,  (ULONG)&width,
                              OGLES2_CCT_GET_HEIGHT, (ULONG)&height,
                              TAG_DONE);
            set_view(scaleLocation, width, height);
            resized = FALSE;
        }
        GetSysTime((TimeVal_Type *)&now);
        if (now.tv_secs != shownSecs) {
            shownSecs = now.tv_secs;
            draw_counter(&tex[TEX_COUNTER], dc, shownSecs);
            tt_upload(&tex[TEX_COUNTER]);
        }
        draw_frame(tex, (now.tv_secs - startSecs) + now.tv_micro * 1e-6f);
    }
    rc = 0;

cleanup:
    if (ctx) {
        for (i = 0; i < TEX_COUNT; i++)
            if (tex[i].name) glDeleteTextures(1, &tex[i].name);
        if (buffers[0]) glDeleteBuffers(2, buffers);
        if (program) glDeleteProgram(program);
        aglDestroyContext(ctx);             /* before its window */
    }
    for (i = 0; i < TEX_COUNT; i++)
        tt_free_pixels(&tex[i]);
    if (win)           CloseWindow(win);
    if (dc)            URPDC_Release(dc);
    OGLES2Close();                          /* harmless if not opened */
    if (TimerBase)     CloseDevice((struct IORequest *)&timerReq);
    if (URPBase)       CloseLibrary(URPBase);
    if (IntuitionBase) CloseLibrary((struct Library *)IntuitionBase);
    return rc;
}
