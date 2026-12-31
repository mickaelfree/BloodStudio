// SPDX-License-Identifier: GPL-3.0-only
// The pipe of orders and the memory shared with the window. File 3 holds two
// pictures: the window reads one while the next is made in the other.
// Blood links the C files of the program only, not those of its packages.
#include "../render/gl.c"
#include <errno.h>
#include <poll.h>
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
