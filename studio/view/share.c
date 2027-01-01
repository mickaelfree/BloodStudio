// SPDX-License-Identifier: GPL-3.0-only
// The pipe of orders and the memory shared with the window. File 3 holds two
// pictures: the window reads one while the next is made in the other.
// Blood links the C files of the program only, not those of its packages.
#define _GNU_SOURCE
#include "../render/gl.c"
#include "../panels/paint.h"
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <spawn.h>
#include <stdint.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

static uint8_t *shared;
static size_t half;

int32_t bs_view_open(void) {
    struct stat s;
    if (fstat(3, &s) || s.st_size < 2) return 0;
    void *at = mmap(NULL, (size_t)s.st_size, PROT_READ | PROT_WRITE, MAP_SHARED, 3, 0);
    if (at == MAP_FAILED) return 0;
    shared = at;
    half = (size_t)s.st_size / 2;
    // Without a graphics card this program takes every core: the window and the
    // game come first.
    if (nice(5) == -1) return 1; // it only helps
    return 1;
}

// 1 when an order can be read, 0 after `ms` without any. -1 waits for ever.
int32_t bs_view_wait(int32_t ms) {
    struct pollfd in = { .fd = 0, .events = POLLIN };
    int n;
    do n = poll(&in, 1, ms); while (n < 0 && errno == EINTR);
    return n > 0;
}

int64_t bs_view_read(uint8_t *out, size_t n) {
    ssize_t got;
    do got = read(0, out, n); while (got < 0 && errno == EINTR);
    return got;
}

// Pixels as the window wants them: blue first, first row at the top.
int32_t bs_view_take(int32_t from, int32_t turned, int32_t w, int32_t h, int32_t slot) {
    size_t size = (size_t)w * (size_t)h * 4;
    if (!shared || size > half || slot < 0 || slot > 1) return 0;
    glBindFramebuffer(GL_READ_FRAMEBUFFER, (GLuint)from);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, (GLuint)turned);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glDisable(GL_SCISSOR_TEST);
    glBlitFramebuffer(0, 0, w, h, 0, h, w, 0, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, (GLuint)turned);
    glPixelStorei(GL_PACK_ALIGNMENT, 4);
    glReadPixels(0, 0, w, h, GL_BGRA, GL_UNSIGNED_INT_8_8_8_8_REV, shared + half * (size_t)slot);
    return glGetError() == GL_NO_ERROR;
}

// Draws what changed of one BillboardGui or SurfaceGui on its picture.
int32_t bs_view_paint(const uint8_t *packet, size_t size, uint8_t *pixels, size_t room, int32_t w, int32_t h, float kx, float ky) {
    if (size < 8 || w < 1 || h < 1 || room < (size_t)w * (size_t)h * 4 || !(kx > 0) || !(ky > 0)) return 0;
    cairo_surface_t *to = cairo_image_surface_create_for_data(pixels, CAIRO_FORMAT_ARGB32, w, h, w * 4);
    bool good = cairo_surface_status(to) == CAIRO_STATUS_SUCCESS;
    if (good) {
        GuiBytes b = { packet + 8, size - 8, false };
        gui_areas(&b, to, kx, ky);
        float mark[GUI_NUMBERS];
        if (gui_whole(&b) == 1) {
            gui_numbers(&b, mark, GUI_NUMBERS);
            cairo_t *cr = b.bad ? NULL : cairo_create(to);
            if (cr) { cairo_scale(cr, kx, ky); gui_mark(cr, mark); cairo_destroy(cr); }
        }
        cairo_surface_flush(to);
        good = !b.bad;
    }
    cairo_surface_destroy(to);
    return good;
}

// The small game of the editor: orders go to one pipe, answers come from the
// other. It ends by itself when this program does.
static int small_in = -1, small_out = -1;

int32_t bs_view_small_start(const uint8_t *tool, size_t n) {
    char path[4096];
    int in[2], out[2];
    pid_t child;
    if (small_in >= 0 || n >= sizeof path) return 0;
    memcpy(path, tool, n);
    path[n] = 0;
    if (pipe2(in, O_CLOEXEC)) return 0;
    if (pipe2(out, O_CLOEXEC)) { close(in[0]); close(in[1]); return 0; }
    posix_spawn_file_actions_t files;
    posix_spawn_file_actions_init(&files);
    posix_spawn_file_actions_adddup2(&files, in[0], 0);
    posix_spawn_file_actions_adddup2(&files, out[1], 1);
    posix_spawn_file_actions_addopen(&files, 2, "/dev/null", O_WRONLY, 0);
    posix_spawn_file_actions_addclose(&files, 3);
    posix_spawn_file_actions_addclose(&files, 4);
    char *args[] = { path, "--live", "--game", NULL }, *env[] = { "LANG=C", NULL };
    bool good = !posix_spawn(&child, path, &files, NULL, args, env);
    posix_spawn_file_actions_destroy(&files);
    close(in[0]); close(out[1]);
    if (!good) { close(in[1]); close(out[0]); return 0; }
    signal(SIGPIPE, SIG_IGN);
    small_in = in[1]; small_out = out[0];
    return 1;
}
void bs_view_small_stop(void) {
    if (small_in < 0) return;
    close(small_in); close(small_out);
    small_in = small_out = -1;
}
int32_t bs_view_small_write(const uint8_t *text, size_t n) {
    while (n) {
        ssize_t sent = write(small_in, text, n);
        if (sent < 0 && errno == EINTR) continue;
        if (sent <= 0) return 0;
        text += sent; n -= (size_t)sent;
    }
    return 1;
}
// Bytes read, or 0 after `ms` without any or at the end.
int64_t bs_view_small_read(uint8_t *out, size_t n, int32_t ms) {
    struct pollfd in = { .fd = small_out, .events = POLLIN };
    int ready;
    do ready = poll(&in, 1, ms); while (ready < 0 && errno == EINTR);
    if (ready <= 0) return 0;
    ssize_t got = read(small_out, out, n);
    return got > 0 ? got : 0;
}
