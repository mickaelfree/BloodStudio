// SPDX-License-Identifier: GPL-3.0-only
// One Linux process per Play. Only the editor supplies source on stdin.
// stdout is a numeric change list. Human-readable messages go to stderr.
#include <lua.h>
#include <luacode.h>
#include <lualib.h>

#include <clocale>
#include <cmath>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <string_view>
#include <sys/resource.h>
#include <unistd.h>

namespace {
constexpr size_t MiB = 1024 * 1024;
constexpr size_t maxSource = 2 * MiB;
constexpr size_t maxUpdates = 2048;
constexpr size_t maxLog = 4096;
char source[maxSource + 1], logText[maxLog];
double updates[maxUpdates][10];
size_t updateCount, logSize, heapBytes;
bool truncated;

void timeout(int) {
    constexpr char msg[] = "Luau: time limit exceeded\n";
    ssize_t ignored = write(STDERR_FILENO, msg, sizeof(msg) - 1);
    (void)ignored;
    _exit(124);
}

bool limit(int kind, rlim_t soft, rlim_t hard) {
    rlimit current;
    if (getrlimit(kind, &current) != 0)
        return false;
    rlimit cap{soft < current.rlim_cur ? soft : current.rlim_cur,
               hard < current.rlim_max ? hard : current.rlim_max};
    return setrlimit(kind, &cap) == 0;
}

bool restrictProcess() {
    if (clearenv() != 0 || !std::setlocale(LC_ALL, "C") ||
        !limit(RLIMIT_CORE, 0, 0) || !limit(RLIMIT_AS, 192 * MiB, 192 * MiB) ||
        !limit(RLIMIT_CPU, 1, 2))
        return false;
    if (std::signal(SIGXCPU, timeout) == SIG_ERR || std::signal(SIGALRM, timeout) == SIG_ERR)
        return false;
    alarm(3);
    return true;
}

// Count only allocations owned by the VM. RLIMIT_AS separately bounds the compiler.
void* allocate(void*, void* ptr, size_t oldSize, size_t size) {
    if (!ptr) oldSize = 0;
    if (size > 48 * MiB - (heapBytes - oldSize))
        return nullptr;
    void* memory = nullptr;
    if (size == 0)
        std::free(ptr);
    else if (!(memory = std::realloc(ptr, size)))
        return nullptr;
    heapBytes = heapBytes - oldSize + size;
    return memory;
}

// Length of one Unicode scalar, rejecting overlong, surrogate and out-of-range values.
size_t scalar(std::string_view text) {
    unsigned char first = text[0];
    if (first < 0x80) return 1;
    if (first < 0xc2 || first > 0xf4) return 0;
    size_t n = first < 0xe0 ? 2 : first < 0xf0 ? 3 : 4;
    if (n > text.size()) return 0;
    for (size_t i = 1; i < n; ++i)
        if ((text[i] & 0xc0) != 0x80) return 0;
    unsigned char second = text[1];
    if ((first == 0xe0 && second < 0xa0) || (first == 0xed && second >= 0xa0) ||
        (first == 0xf0 && second < 0x90) || (first == 0xf4 && second >= 0x90))
        return 0;
    return n;
}

bool isSource(std::string_view text) {
    while (!text.empty()) {
        size_t n = scalar(text);
        if (!n || !text[0]) return false;
        text.remove_prefix(n);
    }
    return true;
}

// Do not split UTF-8, pass terminal escapes, or let print() crowd out failures.
void append(std::string_view text, size_t limit = maxLog - 640) {
    while (!text.empty()) {
        size_t n = scalar(text);
        unsigned char c = text[0];
        bool unsafe = !n || (c < 32 && c != '\n' && c != '\t') || c == 127 ||
                      (c == 0xc2 && (text[1] & 0xe0) == 0x80) ||
                      (c == 0xe2 && text[1] == char(0x80) && (text[2] & 0xf8) == 0xa8) ||
                      (c == 0xe2 && text[1] == char(0x81) && (text[2] & 0xfc) == 0xa4);
        size_t count = unsafe ? 1 : n;
        if (logSize + count > limit) {
            truncated = true;
            return;
        }
        if (unsafe)
            logText[logSize] = '?';
        else
            std::memcpy(logText + logSize, text.data(), n);
        logSize += count;
        text.remove_prefix(n ? n : 1);
    }
}

int logArgs(lua_State* state, bool warning) {
    if (truncated) return 0;
    if (warning) append("warn: ");
    int count = lua_gettop(state);
    for (int i = 1; i <= count && !truncated; ++i) {
        if (i > 1) append("\t");
        size_t size;
        const char* text = luaL_tolstring(state, i, &size);
        append({text, size});
        lua_pop(state, 1);
    }
    append("\n");
    return 0;
}

int logPrint(lua_State* state) { return logArgs(state, false); }
int logWarn(lua_State* state) { return logArgs(state, true); }

int update(lua_State* state) {
    if (lua_gettop(state) != 10)
        luaL_error(state, "expected 10 fields per Part");
    if (updateCount >= maxUpdates)
        luaL_error(state, "too many updates (maximum 2048)");
    for (int i = 0; i < 10; ++i) {
        if (lua_type(state, i + 1) != LUA_TNUMBER)
            luaL_error(state, "expected numeric Part fields");
        double value = lua_tonumber(state, i + 1);
        if (!std::isfinite(value))
            luaL_error(state, "expected finite Part fields");
        updates[updateCount][i] = value;
    }
    ++updateCount;
    return 0;
}

int run(size_t size) {
    size_t length = 0;
    char* code = luau_compile(source, size, nullptr, &length);
    if (!code) {
        append("Luau: compiler allocation failed\n");
        return 2;
    }
    lua_State* state = lua_newstate(allocate, nullptr);
    if (!state) {
        std::free(code);
        append("Luau: cannot create VM\n");
        return 2;
    }
    luaL_openlibs(state);
    for (auto name : {"os", "debug", "getfenv", "setfenv"}) {
        lua_pushnil(state);
        lua_setglobal(state, name);
    }
    lua_pushcfunction(state, logPrint, "print");
    lua_setglobal(state, "print");
    lua_pushcfunction(state, logWarn, "warn");
    lua_setglobal(state, "warn");
    luaL_sandbox(state);
    luaL_sandboxthread(state);
    // The Blood-generated prelude captures this function, then clears the global.
    lua_pushcfunction(state, update, "__bs_update");
    lua_setglobal(state, "__bs_update");

    int load = luau_load(state, "=Main", code, length, 0);
    std::free(code);
    int status = load ? 2 : lua_pcall(state, 0, 0, 0) == 0 ? 0 : 3;
    if (status) {
        append(load ? "\nLuau compile: " : "\nLuau runtime: ", maxLog - 64);
        if (lua_type(state, -1) == LUA_TSTRING) {
            size_t len;
            const char* reason = lua_tolstring(state, -1, &len);
            append({reason, len}, maxLog - 64);
        } else {
            append("non-string error", maxLog - 64);
        }
        append("\n", maxLog - 64);
    }
    lua_close(state);
    return status;
}
} // namespace

int main() {
    if (!restrictProcess()) {
        std::fputs("Luau: cannot establish resource limits\n", stderr);
        return 1;
    }
    size_t size = std::fread(source, 1, sizeof(source), stdin);
    if (std::ferror(stdin) || size > maxSource || !isSource({source, size})) {
        std::fputs("Luau: expected UTF-8 source up to 2 MiB\n", stderr);
        return 1;
    }
    int result = 1;
    try {
        result = run(size);
    } catch (const std::exception&) {
        append("\nLuau: compiler or VM limit exceeded\n", maxLog - 64);
    }
    if (truncated) append("\n[output truncated]\n", maxLog - 32);
    std::fwrite(logText, 1, logSize, stderr);
    if (result) return result;
    for (size_t i = 0; i < updateCount; ++i) {
        for (int j = 0; j < 10; ++j)
            if (std::printf("%.9g%c", updates[i][j], j == 9 ? '\n' : ' ') < 0)
                return 1;
    }
    return std::fflush(stdout) == 0 ? 0 : 1;
}
