/*
 * testogles2christmas_shaders.h - the shaders of testogles2christmas.c.
 *
 * Constant strings on purpose: ogles2.library finds the compiled program by a
 * hash of these exact bytes. Change one and it must be compiled again (by
 * LIBS:v3dglslc, automatically).
 */

/* a_position is x, y and the distance to the eye, 1 being the distance where
 * one unit is half the view's height. Given as w, it makes the perspective. */
static const char christmas_vs[] =
    "attribute vec3 a_position;\n"
    "attribute vec2 a_texcoord;\n"
    "attribute float a_alpha;\n"
    "uniform vec2 u_scale;\n"
    "varying vec2 v_tc;\n"
    "varying float v_alpha;\n"
    "void main() {\n"
    "    v_tc = a_texcoord;\n"
    "    v_alpha = a_alpha;\n"
    "    gl_Position = vec4(a_position.xy * u_scale, 0.0, a_position.z);\n"
    "}\n";

/* Premultiplied texture: all four components are faded together. */
static const char christmas_fs[] =
    "precision mediump float;\n"
    "uniform sampler2D u_tex;\n"
    "varying vec2 v_tc;\n"
    "varying float v_alpha;\n"
    "void main() {\n"
    "    gl_FragColor = texture2D(u_tex, v_tc) * v_alpha;\n"
    "}\n";
