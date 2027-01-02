// SPDX-License-Identifier: GPL-3.0-only
// Thin layer over OpenGL 3.3 / OpenGL ES 3.0. It forwards arrays and names.
// What to draw, in which order and how it is lit is decided in Blood.
//
// The libraries of OpenGL are looked for when a program asks for a card, never
// when it starts: without them, or without these headers, `bs_gl_open` answers
// 0 and the processor draws (board.blood).
#include <dlfcn.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#if defined(__has_include)
#if __has_include(<epoxy/egl.h>) && __has_include(<epoxy/gl.h>)
#define BS_CARD 1
#endif
#endif

#ifdef BS_CARD
#include <epoxy/egl.h>
#include <epoxy/gl.h>

static void *epoxy;
static int refused;

// Stands for every function when there is no OpenGL. glGetError then says 1.
static int64_t bs_nothing(void) { return 1; }

static int bs_found(void) {
    if (refused) return 0;
    if (epoxy) return 1;
    void *egl = dlopen("libEGL.so.1", RTLD_LAZY | RTLD_GLOBAL);
    if (egl) epoxy = dlopen("libepoxy.so.0", RTLD_LAZY | RTLD_GLOBAL);
    if (!epoxy) refused = 1;
    return epoxy != NULL;
}
static void *bs_look(const char *name, void **kept) {
    if (!bs_found()) return NULL;
    if (!*kept) *kept = dlsym(epoxy, name);
    return *kept;
}
// libepoxy keeps a pointer for each function of OpenGL, and plain functions of its own.
#define BS_AT(f) ({ static void *kept; void *p = bs_look("epoxy_" #f, &kept); p ? *(__typeof__(epoxy_##f) *)p : (__typeof__(epoxy_##f))(void *)bs_nothing; })
#define BS_OWN(f) ({ static void *kept; void *p = bs_look(#f, &kept); p ? (__typeof__(&f))p : (__typeof__(&f))(void *)bs_nothing; })
#define epoxy_gl_version() BS_OWN(epoxy_gl_version)()
#define epoxy_is_desktop_gl() BS_OWN(epoxy_is_desktop_gl)()
#define epoxy_has_gl_extension(x) BS_OWN(epoxy_has_gl_extension)(x)
#define epoxy_has_egl_extension(d, x) BS_OWN(epoxy_has_egl_extension)(d, x)
#undef eglBindAPI
#define eglBindAPI BS_AT(eglBindAPI)
#undef eglChooseConfig
#define eglChooseConfig BS_AT(eglChooseConfig)
#undef eglCreateContext
#define eglCreateContext BS_AT(eglCreateContext)
#undef eglDestroyContext
#define eglDestroyContext BS_AT(eglDestroyContext)
#undef eglGetPlatformDisplayEXT
#define eglGetPlatformDisplayEXT BS_AT(eglGetPlatformDisplayEXT)
#undef eglInitialize
#define eglInitialize BS_AT(eglInitialize)
#undef eglMakeCurrent
#define eglMakeCurrent BS_AT(eglMakeCurrent)
#undef eglQueryDevicesEXT
#define eglQueryDevicesEXT BS_AT(eglQueryDevicesEXT)
#undef eglTerminate
#define eglTerminate BS_AT(eglTerminate)
#undef glActiveTexture
#define glActiveTexture BS_AT(glActiveTexture)
#undef glAttachShader
#define glAttachShader BS_AT(glAttachShader)
#undef glBindBuffer
#define glBindBuffer BS_AT(glBindBuffer)
#undef glBindBufferBase
#define glBindBufferBase BS_AT(glBindBufferBase)
#undef glBindFramebuffer
#define glBindFramebuffer BS_AT(glBindFramebuffer)
#undef glBindRenderbuffer
#define glBindRenderbuffer BS_AT(glBindRenderbuffer)
#undef glBindTexture
#define glBindTexture BS_AT(glBindTexture)
#undef glBindVertexArray
#define glBindVertexArray BS_AT(glBindVertexArray)
#undef glBlendFunc
#define glBlendFunc BS_AT(glBlendFunc)
#undef glBlitFramebuffer
#define glBlitFramebuffer BS_AT(glBlitFramebuffer)
#undef glBufferData
#define glBufferData BS_AT(glBufferData)
#undef glCheckFramebufferStatus
#define glCheckFramebufferStatus BS_AT(glCheckFramebufferStatus)
#undef glClear
#define glClear BS_AT(glClear)
#undef glClearColor
#define glClearColor BS_AT(glClearColor)
#undef glClearDepth
#define glClearDepth BS_AT(glClearDepth)
#undef glClearDepthf
#define glClearDepthf BS_AT(glClearDepthf)
#undef glClipControl
#define glClipControl BS_AT(glClipControl)
#undef glColorMask
#define glColorMask BS_AT(glColorMask)
#undef glCompileShader
#define glCompileShader BS_AT(glCompileShader)
#undef glCreateProgram
#define glCreateProgram BS_AT(glCreateProgram)
#undef glCreateShader
#define glCreateShader BS_AT(glCreateShader)
#undef glCullFace
#define glCullFace BS_AT(glCullFace)
#undef glDeleteBuffers
#define glDeleteBuffers BS_AT(glDeleteBuffers)
#undef glDeleteFramebuffers
#define glDeleteFramebuffers BS_AT(glDeleteFramebuffers)
#undef glDeleteProgram
#define glDeleteProgram BS_AT(glDeleteProgram)
#undef glDeleteRenderbuffers
#define glDeleteRenderbuffers BS_AT(glDeleteRenderbuffers)
#undef glDeleteShader
#define glDeleteShader BS_AT(glDeleteShader)
#undef glDeleteTextures
#define glDeleteTextures BS_AT(glDeleteTextures)
#undef glDeleteVertexArrays
#define glDeleteVertexArrays BS_AT(glDeleteVertexArrays)
#undef glDepthFunc
#define glDepthFunc BS_AT(glDepthFunc)
#undef glDepthMask
#define glDepthMask BS_AT(glDepthMask)
#undef glDisable
#define glDisable BS_AT(glDisable)
#undef glDrawArrays
#define glDrawArrays BS_AT(glDrawArrays)
#undef glDrawBuffers
#define glDrawBuffers BS_AT(glDrawBuffers)
#undef glDrawElementsInstanced
#define glDrawElementsInstanced BS_AT(glDrawElementsInstanced)
#undef glEnable
#define glEnable BS_AT(glEnable)
#undef glEnableVertexAttribArray
#define glEnableVertexAttribArray BS_AT(glEnableVertexAttribArray)
#undef glFinish
#define glFinish BS_AT(glFinish)
#undef glFramebufferRenderbuffer
#define glFramebufferRenderbuffer BS_AT(glFramebufferRenderbuffer)
#undef glFramebufferTexture2D
#define glFramebufferTexture2D BS_AT(glFramebufferTexture2D)
#undef glGenBuffers
#define glGenBuffers BS_AT(glGenBuffers)
#undef glGenFramebuffers
#define glGenFramebuffers BS_AT(glGenFramebuffers)
#undef glGenRenderbuffers
#define glGenRenderbuffers BS_AT(glGenRenderbuffers)
#undef glGenTextures
#define glGenTextures BS_AT(glGenTextures)
#undef glGenVertexArrays
#define glGenVertexArrays BS_AT(glGenVertexArrays)
#undef glGenerateMipmap
#define glGenerateMipmap BS_AT(glGenerateMipmap)
#undef glGetError
#define glGetError BS_AT(glGetError)
#undef glGetFloatv
#define glGetFloatv BS_AT(glGetFloatv)
#undef glGetIntegerv
#define glGetIntegerv BS_AT(glGetIntegerv)
#undef glGetProgramInfoLog
#define glGetProgramInfoLog BS_AT(glGetProgramInfoLog)
#undef glGetProgramiv
#define glGetProgramiv BS_AT(glGetProgramiv)
#undef glGetShaderInfoLog
#define glGetShaderInfoLog BS_AT(glGetShaderInfoLog)
#undef glGetShaderiv
#define glGetShaderiv BS_AT(glGetShaderiv)
#undef glGetString
#define glGetString BS_AT(glGetString)
#undef glGetUniformBlockIndex
#define glGetUniformBlockIndex BS_AT(glGetUniformBlockIndex)
#undef glGetUniformLocation
#define glGetUniformLocation BS_AT(glGetUniformLocation)
#undef glLinkProgram
#define glLinkProgram BS_AT(glLinkProgram)
#undef glPixelStorei
#define glPixelStorei BS_AT(glPixelStorei)
#undef glPolygonOffset
#define glPolygonOffset BS_AT(glPolygonOffset)
#undef glReadBuffer
#define glReadBuffer BS_AT(glReadBuffer)
#undef glReadPixels
#define glReadPixels BS_AT(glReadPixels)
#undef glRenderbufferStorageMultisample
#define glRenderbufferStorageMultisample BS_AT(glRenderbufferStorageMultisample)
#undef glScissor
#define glScissor BS_AT(glScissor)
#undef glShaderSource
#define glShaderSource BS_AT(glShaderSource)
#undef glTexImage2D
#define glTexImage2D BS_AT(glTexImage2D)
#undef glTexImage3D
#define glTexImage3D BS_AT(glTexImage3D)
#undef glTexParameterf
#define glTexParameterf BS_AT(glTexParameterf)
#undef glTexParameteri
#define glTexParameteri BS_AT(glTexParameteri)
#undef glTexSubImage3D
#define glTexSubImage3D BS_AT(glTexSubImage3D)
#undef glUniform1i
#define glUniform1i BS_AT(glUniform1i)
#undef glUniform4fv
#define glUniform4fv BS_AT(glUniform4fv)
#undef glUniformBlockBinding
#define glUniformBlockBinding BS_AT(glUniformBlockBinding)
#undef glUseProgram
#define glUseProgram BS_AT(glUseProgram)
#undef glVertexAttribDivisor
#define glVertexAttribDivisor BS_AT(glVertexAttribDivisor)
#undef glVertexAttribPointer
#define glVertexAttribPointer BS_AT(glVertexAttribPointer)
#undef glViewport
#define glViewport BS_AT(glViewport)

static EGLDisplay display = EGL_NO_DISPLAY;
static EGLContext context = EGL_NO_CONTEXT;

static int start(EGLDisplay d) {
    if (d == EGL_NO_DISPLAY || !eglInitialize(d, NULL, NULL)) return 0;
    if (eglBindAPI(EGL_OPENGL_API)) {
        const EGLint want[] = { EGL_SURFACE_TYPE, 0, EGL_RENDERABLE_TYPE, EGL_OPENGL_BIT, EGL_NONE };
        EGLConfig config = NULL;
        EGLint count = 0;
        if (!eglChooseConfig(d, want, &config, 1, &count) || !count) config = EGL_NO_CONFIG_KHR;
        const EGLint wish[] = { EGL_CONTEXT_MAJOR_VERSION, 3, EGL_CONTEXT_MINOR_VERSION, 3,
                                EGL_CONTEXT_OPENGL_PROFILE_MASK, EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT, EGL_NONE };
        context = eglCreateContext(d, config, EGL_NO_CONTEXT, wish);
        if (context != EGL_NO_CONTEXT && eglMakeCurrent(d, EGL_NO_SURFACE, EGL_NO_SURFACE, context)) {
            display = d;
            return 1;
        }
        if (context != EGL_NO_CONTEXT) eglDestroyContext(d, context);
        context = EGL_NO_CONTEXT;
    }
    eglTerminate(d);
    return 0;
}

// A context without a window. way: 0 any, 1 as Mesa does, 2 through the list of
// graphics cards, for drivers without the first way.
static int32_t bs_open(int32_t way) {
    if (!bs_found()) return 0;
    if (context != EGL_NO_CONTEXT) return eglMakeCurrent(display, EGL_NO_SURFACE, EGL_NO_SURFACE, context);
    int mesa = epoxy_has_egl_extension(EGL_NO_DISPLAY, "EGL_MESA_platform_surfaceless");
    int cards = epoxy_has_egl_extension(EGL_NO_DISPLAY, "EGL_EXT_platform_device")
             && epoxy_has_egl_extension(EGL_NO_DISPLAY, "EGL_EXT_device_enumeration");
    if (way != 2 && mesa && start(eglGetPlatformDisplayEXT(EGL_PLATFORM_SURFACELESS_MESA, EGL_DEFAULT_DISPLAY, NULL))) return 1;
    if (way == 1 || !cards) return 0;
    EGLDeviceEXT all[16];
    EGLint count = 0;
    if (!eglQueryDevicesEXT(16, all, &count)) return 0;
    for (EGLint i = 0; i < count; i++)
        if (start(eglGetPlatformDisplayEXT(EGL_PLATFORM_DEVICE_EXT, all[i], NULL))) return 1;
    return 0;
}

// After a refusal nothing calls OpenGL any more: without a context libepoxy
// would stop the program.
int32_t bs_gl_open(int32_t way) {
    int32_t ok = bs_open(way);
    if (!ok && way == 0) refused = 1;
    return ok;
}

void bs_gl_close(void) {
    if (display == EGL_NO_DISPLAY) return;
    eglMakeCurrent(display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
    if (context != EGL_NO_CONTEXT) eglDestroyContext(display, context);
    eglTerminate(display);
    display = EGL_NO_DISPLAY;
    context = EGL_NO_CONTEXT;
}

// 0 version x 10, 1 is OpenGL ES, 2 glClipControl, 3 anisotropy, 4 samples,
// 5 texture side, 6 oldest error, 7 framebuffer bound by the window.
int32_t bs_gl_limit(int32_t what) {
    GLint n = 0;
    GLfloat f = 1;
    switch (what) {
    case 0: return epoxy_gl_version();
    case 1: return !epoxy_is_desktop_gl();
    case 2: return epoxy_is_desktop_gl() && (epoxy_gl_version() >= 45 || epoxy_has_gl_extension("GL_ARB_clip_control"));
    case 3: if (epoxy_has_gl_extension("GL_EXT_texture_filter_anisotropic") || epoxy_gl_version() >= 46)
                glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &f);
            return (int32_t)f;
    case 4: glGetIntegerv(GL_MAX_SAMPLES, &n); return n;
    case 5: glGetIntegerv(GL_MAX_TEXTURE_SIZE, &n); return n;
    case 6: return (int32_t)glGetError();
    case 7: glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &n); return n;
    }
    return 0;
}

int32_t bs_gl_name(uint8_t *out, size_t room) {
    const char *s = (const char *)glGetString(GL_RENDERER);
    size_t n = s ? strlen(s) : 0;
    if (n > room) n = room;
    if (n) memcpy(out, s, n);
    return (int32_t)n;
}

static GLuint stage(GLenum kind, const uint8_t *text, size_t n, uint8_t *log, size_t room, GLsizei *said) {
    GLuint id = glCreateShader(kind);
    const GLchar *p = (const GLchar *)text;
    GLint len = (GLint)n, ok = 0;
    glShaderSource(id, 1, &p, &len);
    glCompileShader(id);
    glGetShaderiv(id, GL_COMPILE_STATUS, &ok);
    if (ok) return id;
    glGetShaderInfoLog(id, (GLsizei)room, said, (GLchar *)log);
    glDeleteShader(id);
    return 0;
}

// Uniform block 0 is "Frame", samplers named t0..t15 read units 0..15.
// A negative answer is minus the length of the message in log.
int32_t bs_gl_program(const uint8_t *vs, size_t vn, const uint8_t *fs, size_t fn, uint8_t *log, size_t room) {
    GLsizei said = 0;
    GLuint v = stage(GL_VERTEX_SHADER, vs, vn, log, room, &said);
    if (!v) return -(int32_t)said - 1;
    GLuint f = stage(GL_FRAGMENT_SHADER, fs, fn, log, room, &said);
    if (!f) { glDeleteShader(v); return -(int32_t)said - 1; }
    GLuint id = glCreateProgram();
    glAttachShader(id, v);
    glAttachShader(id, f);
    glLinkProgram(id);
    glDeleteShader(v);
    glDeleteShader(f);
    GLint ok = 0;
    glGetProgramiv(id, GL_LINK_STATUS, &ok);
    if (!ok) {
        glGetProgramInfoLog(id, (GLsizei)room, &said, (GLchar *)log);
        glDeleteProgram(id);
        return -(int32_t)said - 1;
    }
    GLuint block = glGetUniformBlockIndex(id, "Frame");
    if (block != GL_INVALID_INDEX) glUniformBlockBinding(id, block, 0);
    glUseProgram(id);
    char name[4] = "t0";
    for (int i = 0; i < 16; i++) {
        if (i < 10) { name[1] = (char)('0' + i); name[2] = 0; }
        else { name[1] = '1'; name[2] = (char)('0' + i - 10); name[3] = 0; }
        GLint at = glGetUniformLocation(id, name);
        if (at >= 0) glUniform1i(at, i);
    }
    return (int32_t)id;
}

void bs_gl_use(int32_t program) { glUseProgram((GLuint)program); }

// The uniform "pass": a few vec4 that change between passes.
void bs_gl_pass(int32_t program, const float *v, size_t n) {
    GLint at = glGetUniformLocation((GLuint)program, "pass");
    if (at >= 0) glUniform4fv(at, (GLsizei)(n / 4), v);
}

static const GLenum targets[] = { GL_ARRAY_BUFFER, GL_ELEMENT_ARRAY_BUFFER, GL_UNIFORM_BUFFER };

// kind: 0 numbers per vertex or object, 1 indices, 2 the uniform block. id 0 makes one.
int32_t bs_gl_floats(int32_t kind, int32_t id, const float *v, size_t n, int32_t often) {
    GLuint b = (GLuint)id;
    if (!b) glGenBuffers(1, &b);
    glBindVertexArray(0);
    glBindBuffer(targets[kind], b);
    glBufferData(targets[kind], (GLsizeiptr)(n * sizeof *v), v, often ? GL_STREAM_DRAW : GL_STATIC_DRAW);
    if (kind == 2) glBindBufferBase(GL_UNIFORM_BUFFER, 0, b);
    return (int32_t)b;
}

int32_t bs_gl_indices(int32_t id, const uint32_t *v, size_t n) {
    GLuint b = (GLuint)id;
    if (!b) glGenBuffers(1, &b);
    glBindVertexArray(0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, b);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, (GLsizeiptr)(n * sizeof *v), v, GL_STATIC_DRAW);
    return (int32_t)b;
}

// Vertices: x y z, nx ny nz, u v, r g b a: 12 floats.
int32_t bs_gl_shape(int32_t vertices, int32_t indices) {
    static const int sizes[] = { 3, 3, 2, 4 };
    GLuint id = 0;
    glGenVertexArrays(1, &id);
    glBindVertexArray(id);
    glBindBuffer(GL_ARRAY_BUFFER, (GLuint)vertices);
    size_t at = 0;
    for (GLuint i = 0; i < 4; i++) {
        glEnableVertexAttribArray(i);
        glVertexAttribPointer(i, sizes[i], GL_FLOAT, GL_FALSE, 48, (void *)at);
        at += (size_t)sizes[i] * 4;
    }
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, (GLuint)indices);
    glBindVertexArray(0);
    return (int32_t)id;
}

void bs_gl_drop(int32_t kind, int32_t id) {
    GLuint n = (GLuint)id;
    if (kind == 0) glDeleteBuffers(1, &n);
    else if (kind == 1) glDeleteVertexArrays(1, &n);
    else if (kind == 2) glDeleteTextures(1, &n);
    else if (kind == 3) glDeleteFramebuffers(1, &n);
    else if (kind == 4) glDeleteRenderbuffers(1, &n);
    else if (kind == 5) glDeleteProgram(n);
}

// Objects are rows of `rows` vec4 in `list`, read from object number `first`.
void bs_gl_draw(int32_t shape, int32_t list, int32_t rows, int32_t first, int32_t objects, int32_t from, int32_t indices) {
    glBindVertexArray((GLuint)shape);
    glBindBuffer(GL_ARRAY_BUFFER, (GLuint)list);
    for (int i = 0; i < rows; i++) {
        glEnableVertexAttribArray((GLuint)(4 + i));
        glVertexAttribPointer((GLuint)(4 + i), 4, GL_FLOAT, GL_FALSE, rows * 16,
                              (void *)(((size_t)first * (size_t)rows + (size_t)i) * 16));
        glVertexAttribDivisor((GLuint)(4 + i), 1);
    }
    glDrawElementsInstanced(GL_TRIANGLES, indices, GL_UNSIGNED_INT, (void *)((size_t)from * 4), objects);
}

static GLuint blank;

// One triangle over the whole picture, without vertices.
void bs_gl_cover(void) {
    if (!blank) glGenVertexArrays(1, &blank);
    glBindVertexArray(blank);
    glDrawArrays(GL_TRIANGLES, 0, 3);
}

typedef struct { GLint inside; GLenum format, type; } Kind;
static const Kind kinds[] = {
    { GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE },            // 0
    { GL_SRGB8_ALPHA8, GL_RGBA, GL_UNSIGNED_BYTE },     // 1
    { GL_RGBA16F, GL_RGBA, GL_HALF_FLOAT },             // 2
    { GL_DEPTH_COMPONENT32F, GL_DEPTH_COMPONENT, GL_FLOAT }, // 3
    { GL_RG8, GL_RG, GL_UNSIGNED_BYTE },                // 4
    { GL_R16F, GL_RED, GL_HALF_FLOAT },                 // 5
    { GL_R8, GL_RED, GL_UNSIGNED_BYTE },                // 6
    { GL_RGB10_A2, GL_RGBA, GL_UNSIGNED_INT_2_10_10_10_REV }, // 7
};

// form: 0 flat, 1 cube (six pictures in a row), 2 volume, 3 list of pictures.
// flags: 1 repeat, 2 smooth, 4 smaller copies, 8 anisotropic.
// Without bytes, an empty picture to draw into.
int32_t bs_gl_texture(int32_t id, int32_t form, int32_t kind, int32_t w, int32_t h, int32_t d,
                      const uint8_t *bytes, size_t n, int32_t flags) {
    static const GLenum forms[] = { GL_TEXTURE_2D, GL_TEXTURE_CUBE_MAP, GL_TEXTURE_3D, GL_TEXTURE_2D_ARRAY };
    GLenum t = forms[form];
    const Kind *k = &kinds[kind];
    GLuint tex = (GLuint)id;
    if (!tex) glGenTextures(1, &tex);
    glActiveTexture(GL_TEXTURE15);
    glBindTexture(t, tex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    const void *p = n ? bytes : NULL;
    if (form == 0) glTexImage2D(t, 0, k->inside, w, h, 0, k->format, k->type, p);
    else if (form == 1) {
        for (int i = 0; i < 6; i++)
            glTexImage2D((GLenum)(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i), 0, k->inside, w, h, 0, k->format, k->type,
                         p ? bytes + (size_t)i * (n / 6) : NULL);
    } else glTexImage3D(t, 0, k->inside, w, h, d, 0, k->format, k->type, p);
    GLint wrap = flags & 1 ? GL_REPEAT : GL_CLAMP_TO_EDGE;
    glTexParameteri(t, GL_TEXTURE_WRAP_S, wrap);
    glTexParameteri(t, GL_TEXTURE_WRAP_T, wrap);
    if (form == 1 || form == 2) glTexParameteri(t, GL_TEXTURE_WRAP_R, wrap);
    glTexParameteri(t, GL_TEXTURE_MAG_FILTER, flags & 2 ? GL_LINEAR : GL_NEAREST);
    glTexParameteri(t, GL_TEXTURE_MIN_FILTER, flags & 4 ? GL_LINEAR_MIPMAP_LINEAR : flags & 2 ? GL_LINEAR : GL_NEAREST);
    if (flags & 4) glGenerateMipmap(t);
    if (flags & 8) {
        int32_t most = bs_gl_limit(3);
        if (most > 1) glTexParameterf(t, GL_TEXTURE_MAX_ANISOTROPY_EXT, most < 8 ? (GLfloat)most : 8.0f);
    }
    if (form == 1 && epoxy_is_desktop_gl()) glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);
    return (int32_t)tex;
}

// Change a box of a volume of colours.
void bs_gl_cubes(int32_t id, int32_t x, int32_t y, int32_t z, int32_t w, int32_t h, int32_t d, const uint8_t *bytes, size_t n) {
    if (n != (size_t)w * (size_t)h * (size_t)d * 4) return;
    glActiveTexture(GL_TEXTURE15);
    glBindTexture(GL_TEXTURE_3D, (GLuint)id);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexSubImage3D(GL_TEXTURE_3D, 0, x, y, z, w, h, d, GL_RGBA, GL_UNSIGNED_BYTE, bytes);
}

// One smaller copy of a flat picture, given by Blood.
void bs_gl_level(int32_t id, int32_t kind, int32_t level, int32_t w, int32_t h, const uint8_t *bytes, size_t n) {
    const Kind *k = &kinds[kind];
    (void)n;
    glActiveTexture(GL_TEXTURE15);
    glBindTexture(GL_TEXTURE_2D, (GLuint)id);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, level, k->inside, w, h, 0, k->format, k->type, bytes);
}

// One smaller copy of a cube, given by Blood instead of glGenerateMipmap.
void bs_gl_cube_level(int32_t id, int32_t kind, int32_t level, int32_t side, const uint8_t *bytes, size_t n) {
    const Kind *k = &kinds[kind];
    glActiveTexture(GL_TEXTURE15);
    glBindTexture(GL_TEXTURE_CUBE_MAP, (GLuint)id);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    for (int i = 0; i < 6; i++)
        glTexImage2D((GLenum)(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i), level, k->inside, side, side, 0, k->format, k->type,
                     bytes + (size_t)i * (n / 6));
}

void bs_gl_bind(int32_t unit, int32_t form, int32_t id) {
    static const GLenum forms[] = { GL_TEXTURE_2D, GL_TEXTURE_CUBE_MAP, GL_TEXTURE_3D, GL_TEXTURE_2D_ARRAY };
    glActiveTexture((GLenum)(GL_TEXTURE0 + unit));
    glBindTexture(forms[form], (GLuint)id);
}

// A surface with several samples per pixel, to smooth edges.
int32_t bs_gl_samples(int32_t kind, int32_t w, int32_t h, int32_t samples) {
    GLuint id = 0;
    glGenRenderbuffers(1, &id);
    glBindRenderbuffer(GL_RENDERBUFFER, id);
    glRenderbufferStorageMultisample(GL_RENDERBUFFER, samples, (GLenum)kinds[kind].inside, w, h);
    return (int32_t)id;
}

// A place to draw into, from textures or from surfaces with samples. 0 when refused.
int32_t bs_gl_target(int32_t color, int32_t depth, int32_t sampled) {
    GLint before = 0;
    GLuint id = 0;
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &before);
    glGenFramebuffers(1, &id);
    glBindFramebuffer(GL_FRAMEBUFFER, id);
    if (sampled) {
        if (color) glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, (GLuint)color);
        if (depth) glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, (GLuint)depth);
    } else {
        if (color) glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, (GLuint)color, 0);
        if (depth) glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, (GLuint)depth, 0);
    }
    if (!color) { const GLenum none = GL_NONE; glDrawBuffers(1, &none); glReadBuffer(GL_NONE); }
    int ok = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)before);
    if (ok) return (int32_t)id;
    glDeleteFramebuffers(1, &id);
    return 0;
}

void bs_gl_into(int32_t target, int32_t x, int32_t y, int32_t w, int32_t h) {
    glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)target);
    glViewport(x, y, w, h);
    glScissor(x, y, w, h);
    glEnable(GL_SCISSOR_TEST);
}

// Draw only in this part of the place given to `into`. No size: everywhere.
void bs_gl_only(int32_t x, int32_t y, int32_t w, int32_t h) {
    if (!w) glDisable(GL_SCISSOR_TEST);
    else glScissor(x, y, w, h);
}

// what: 1 colour, 2 depth.
void bs_gl_clear(int32_t what, float r, float g, float b, float a, float depth) {
    glDepthMask(GL_TRUE);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glClearColor(r, g, b, a);
    if (epoxy_is_desktop_gl()) glClearDepth(depth); else glClearDepthf(depth);
    glClear((what & 1 ? GL_COLOR_BUFFER_BIT : 0) | (what & 2 ? GL_DEPTH_BUFFER_BIT : 0));
}

// Copy colour (1) or depth (2) between places of the same size.
void bs_gl_copy(int32_t from, int32_t to, int32_t what, int32_t w, int32_t h) {
    glBindFramebuffer(GL_READ_FRAMEBUFFER, (GLuint)from);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, (GLuint)to);
    glDisable(GL_SCISSOR_TEST);
    glBlitFramebuffer(0, 0, w, h, 0, 0, w, h, what & 1 ? GL_COLOR_BUFFER_BIT : GL_DEPTH_BUFFER_BIT, GL_NEAREST);
}

// flags: 1 test depth, 2 write depth, 4 nearer is larger, 8 write colour, 16 hide backs,
// 32 mix with what is behind (premultiplied), 64 depth from 0 to 1, 128 flatten what is
// before the near plane, 256 add light, 2048 multiply, 512 pull towards the camera (decals), 1024 hide fronts.
void bs_gl_state(int32_t flags) {
#define SET(bit, what) do { if (flags & (bit)) glEnable(what); else glDisable(what); } while (0)
    SET(1, GL_DEPTH_TEST);
    glDepthFunc(flags & 4 ? GL_GEQUAL : GL_LEQUAL);
    glDepthMask(flags & 2 ? GL_TRUE : GL_FALSE);
    GLboolean c = flags & 8 ? GL_TRUE : GL_FALSE;
    glColorMask(c, c, c, c);
    if (flags & (16 | 1024)) { glEnable(GL_CULL_FACE); glCullFace(flags & 16 ? GL_BACK : GL_FRONT); }
    else glDisable(GL_CULL_FACE);
    if (flags & 2048) { glEnable(GL_BLEND); glBlendFunc(GL_ZERO, GL_SRC_COLOR); }
    else if (flags & (32 | 256)) { glEnable(GL_BLEND); glBlendFunc(GL_ONE, flags & 256 ? GL_ONE : GL_ONE_MINUS_SRC_ALPHA); }
    else glDisable(GL_BLEND);
    SET(512, GL_POLYGON_OFFSET_FILL);
    if (flags & 512) glPolygonOffset(flags & 4 ? 1.0f : -1.0f, flags & 4 ? 2.0f : -2.0f);
    glDisable(GL_STENCIL_TEST);
    glDisable(GL_DITHER);
    if (epoxy_is_desktop_gl()) {
        SET(128, GL_DEPTH_CLAMP);
        glDisable(GL_FRAMEBUFFER_SRGB);
        if (bs_gl_limit(2)) glClipControl(GL_LOWER_LEFT, flags & 64 ? GL_ZERO_TO_ONE : GL_NEGATIVE_ONE_TO_ONE);
    }
#undef SET
}

// RGBA bytes of the last place drawn, first row at the bottom.
void bs_gl_read(int32_t target, int32_t w, int32_t h, uint8_t *out, size_t n) {
    if (n < (size_t)w * (size_t)h * 4) return;
    glBindFramebuffer(GL_READ_FRAMEBUFFER, (GLuint)target);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, out);
}

void bs_gl_wait(void) { glFinish(); }

#else // no headers of OpenGL here: no card.
int32_t bs_gl_open(int32_t way) { (void)way; return 0; }
void bs_gl_close(void) { }
int32_t bs_gl_limit(int32_t what) { (void)what; return 0; }
int32_t bs_gl_name(uint8_t *out, size_t room) { (void)out; (void)room; return 0; }
int32_t bs_gl_program(const uint8_t *vs, size_t vn, const uint8_t *fs, size_t fn, uint8_t *log, size_t room) { (void)vs; (void)vn; (void)fs; (void)fn; (void)log; (void)room; return 0; }
void bs_gl_use(int32_t program) { (void)program; }
void bs_gl_pass(int32_t program, const float *v, size_t n) { (void)program; (void)v; (void)n; }
int32_t bs_gl_floats(int32_t kind, int32_t id, const float *v, size_t n, int32_t often) { (void)kind; (void)id; (void)v; (void)n; (void)often; return 0; }
int32_t bs_gl_indices(int32_t id, const uint32_t *v, size_t n) { (void)id; (void)v; (void)n; return 0; }
int32_t bs_gl_shape(int32_t vertices, int32_t indices) { (void)vertices; (void)indices; return 0; }
void bs_gl_drop(int32_t kind, int32_t id) { (void)kind; (void)id; }
void bs_gl_draw(int32_t shape, int32_t list, int32_t rows, int32_t first, int32_t objects, int32_t from, int32_t indices) { (void)shape; (void)list; (void)rows; (void)first; (void)objects; (void)from; (void)indices; }
void bs_gl_cover(void) { }
int32_t bs_gl_texture(int32_t id, int32_t form, int32_t kind, int32_t w, int32_t h, int32_t d, const uint8_t *bytes, size_t n, int32_t flags) { (void)id; (void)form; (void)kind; (void)w; (void)h; (void)d; (void)bytes; (void)n; (void)flags; return 0; }
void bs_gl_cubes(int32_t id, int32_t x, int32_t y, int32_t z, int32_t w, int32_t h, int32_t d, const uint8_t *bytes, size_t n) { (void)id; (void)x; (void)y; (void)z; (void)w; (void)h; (void)d; (void)bytes; (void)n; }
void bs_gl_level(int32_t id, int32_t kind, int32_t level, int32_t w, int32_t h, const uint8_t *bytes, size_t n) { (void)id; (void)kind; (void)level; (void)w; (void)h; (void)bytes; (void)n; }
void bs_gl_cube_level(int32_t id, int32_t kind, int32_t level, int32_t side, const uint8_t *bytes, size_t n) { (void)id; (void)kind; (void)level; (void)side; (void)bytes; (void)n; }
void bs_gl_bind(int32_t unit, int32_t form, int32_t id) { (void)unit; (void)form; (void)id; }
int32_t bs_gl_samples(int32_t kind, int32_t w, int32_t h, int32_t samples) { (void)kind; (void)w; (void)h; (void)samples; return 0; }
int32_t bs_gl_target(int32_t color, int32_t depth, int32_t sampled) { (void)color; (void)depth; (void)sampled; return 0; }
void bs_gl_into(int32_t target, int32_t x, int32_t y, int32_t w, int32_t h) { (void)target; (void)x; (void)y; (void)w; (void)h; }
void bs_gl_only(int32_t x, int32_t y, int32_t w, int32_t h) { (void)x; (void)y; (void)w; (void)h; }
void bs_gl_clear(int32_t what, float r, float g, float b, float a, float depth) { (void)what; (void)r; (void)g; (void)b; (void)a; (void)depth; }
void bs_gl_copy(int32_t from, int32_t to, int32_t what, int32_t w, int32_t h) { (void)from; (void)to; (void)what; (void)w; (void)h; }
void bs_gl_state(int32_t flags) { (void)flags; }
void bs_gl_read(int32_t target, int32_t w, int32_t h, uint8_t *out, size_t n) { (void)target; (void)w; (void)h; (void)out; (void)n; }
void bs_gl_wait(void) { }
#endif
