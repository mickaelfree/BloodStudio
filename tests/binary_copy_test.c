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
extern ssize_t __real_pread(int, void *, size_t, off_t);
extern int __real_fsync(int);

static const char *mode;
static unsigned writes, reads, syncs;
static uint8_t input[256 * 1024];
static size_t size, verified;

static bool is(const char *name) { return !strcmp(mode, name); }

// Simulate an interrupted syscall followed by short writes.
ssize_t __wrap_write(int fd, const void *buf, size_t count) {
    ++writes;
    if (writes == 1 || (is("full") && writes == 4)) {
        errno = writes == 1 ? EINTR : ENOSPC;
        return -1;
    }
    return __real_write(fd, buf, count > 31 ? 31 : count);
}

// Change real staged bytes after the writer has finished, without modifying
// the source in memory. All four corruptions still produce a successful sync.
int __wrap_fsync(int fd) {
    ++syncs;
    if (is("sync-error")) {
        errno = EIO;
        return -1;
    }
    if (is("middle") || is("last")) {
        assert(size > 0);
        size_t at = is("middle") ? size / 2 : size - 1;
        uint8_t byte = input[at] ^ 1;
        assert(pwrite(fd, &byte, 1, (off_t)at) == 1);
    }
    if (is("long")) assert(pwrite(fd, "!", 1, (off_t)size) == 1);
    if (is("short")) assert(ftruncate(fd, (off_t)size - 1) == 0);
    return __real_fsync(fd);
}

ssize_t __wrap_pread(int fd, void *buf, size_t count, off_t offset) {
    assert(syncs && offset == (off_t)verified);
    ++reads;
    if (reads == 1) {
        errno = EINTR;
        return -1;
    }
    if (reads == 3 && is("read-error")) {
        errno = EIO;
        return -1;
    }
    if (reads == 3 && is("early-eof")) return 0;
    ssize_t got = __real_pread(fd, buf, count > 4093 ? 4093 : count, offset);
    if (got > 0) verified += (size_t)got;
    return got;
}

int main(int argc, char **argv) {
    assert(argc == 3);
    mode = argv[2];
    size = fread(input, 1, sizeof(input), stdin);
    assert(size < sizeof(input) && feof(stdin) && !ferror(stdin));
    const uint8_t *path = (const uint8_t *)argv[1];
    size_t length = strlen(argv[1]);
    assert(!bs_save_copy(NULL, length, input, size));
    assert(!bs_save_copy(path, 0, input, size));
    assert(!bs_save_copy(path, length + 1, input, size));
    assert(!bs_save_copy(path, length, NULL, 1));
    assert(writes == 0 && reads == 0 && syncs == 0);
    bool ok = bs_save_copy(path, length, size ? input : NULL, size);
    assert(ok == is("new"));
    if (ok) {
        assert(writes == (size ? 1 + (size + 30) / 31 : 0));
        assert(syncs && verified == size);
    }
    if (is("full")) assert(writes == 4 && !syncs);
    if (is("sync-error")) assert(syncs && !reads);
    if (is("long") || is("short")) assert(syncs);
    if (is("read-error") || is("early-eof")) assert(reads == 3);
    if (is("middle")) assert(verified > size / 2);
    if (is("last")) assert(verified == size);
    return 0;
}
