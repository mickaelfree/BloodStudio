// SPDX-License-Identifier: GPL-3.0-only
// Exercise the real GTK editor's create-only writer with arbitrary binary input.
#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <unistd.h>

extern bool bs_save_copy(const uint8_t *, size_t, const uint8_t *, size_t);
extern ssize_t __real_write(int, const void *, size_t);

static unsigned calls;
static bool fail_write;

// GNU ld wraps only writes from the linked objects. Simulate an interrupted
// syscall, then several short writes. ENOSPC must never expose a partial copy.
ssize_t __wrap_write(int fd, const void *buf, size_t count) {
    ++calls;
    if (calls == 1 || (fail_write && calls == 4)) {
        errno = calls == 1 ? EINTR : ENOSPC;
        return -1;
    }
    return __real_write(fd, buf, count > 31 ? 31 : count);
}

int main(int argc, char **argv) {
    assert(argc == 3);
    static uint8_t data[65536];
    size_t n = fread(data, 1, sizeof(data), stdin);
    assert(n > 64 && n < sizeof(data) && feof(stdin) && !ferror(stdin));
    const uint8_t *path = (const uint8_t *)argv[1];
    size_t length = strlen(argv[1]);
    assert(!bs_save_copy(NULL, length, data, n));
    assert(!bs_save_copy(path, 0, data, n));
    assert(!bs_save_copy(path, length + 1, data, n));
    assert(!bs_save_copy(path, length, NULL, n));
    assert(calls == 0);
    fail_write = strcmp(argv[2], "full") == 0;
    bool ok = bs_save_copy(path, length, data, n);
    assert(ok == (strcmp(argv[2], "new") == 0));
    if (ok) assert(calls == 1 + (n + 30) / 31);
    if (fail_write) assert(calls == 4);
    return 0;
}
