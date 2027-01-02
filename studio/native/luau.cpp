// SPDX-License-Identifier: GPL-3.0-only
// One Linux process per Play. Only the editor supplies source on stdin.
// stdout is a numeric change list. Human-readable messages go to stderr.
// `--check` only compiles the program. `--live` keeps the game in memory and
// answers orders until stdin closes, see docs/PLAY.md.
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
#include <string>
#include <string_view>
#include <sys/resource.h>
#include <sys/time.h>
#include <unistd.h>

namespace {
constexpr size_t MiB = 1024 * 1024;
// `--game` plays a whole existing game for the studio command. The editor
// never passes it: its Play button keeps the small limits.
struct Limits {
    size_t source, updates, log, heap, memory;
    rlim_t cpu;
    unsigned seconds;
};
constexpr Limits small{2 * MiB, 2048, 4096, 48 * MiB, 192 * MiB, 1, 3};
// Thirty seconds of processor. The other limit only ends a program that waits: a busy
// computer must not stop a game that runs well, even twenty times slower.
constexpr Limits whole{24 * MiB, 65536, 256 * 1024, 640 * MiB, 2048 * MiB, 30, 600};
Limits most = small;
char *source, *logText;
double (*updates)[10];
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

bool restrictProcess(bool live) {
    if (clearenv() != 0 || !std::setlocale(LC_ALL, "C") ||
        !limit(RLIMIT_CORE, 0, 0) || !limit(RLIMIT_AS, most.memory, most.memory) ||
        (!live && !limit(RLIMIT_CPU, most.cpu, most.cpu + 1)))
        return false;
    // A live play lasts as long as the player wants: `allow` limits each step.
    if (live) return true;
    if (std::signal(SIGXCPU, timeout) == SIG_ERR || std::signal(SIGALRM, timeout) == SIG_ERR)
        return false;
    alarm(most.seconds);
    return true;
}

// Count only allocations owned by the VM. RLIMIT_AS separately bounds the compiler.
void* allocate(void*, void* ptr, size_t oldSize, size_t size) {
    if (!ptr) oldSize = 0;
    if (size > most.heap - (heapBytes - oldSize))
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
void append(std::string_view text, size_t limit = most.log - 640) {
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
    if (updateCount >= most.updates)
        luaL_error(state, "too many updates (maximum %d)", int(most.updates));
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

// Scripts of a live play share this: one answer is one write, at the end of a step.
std::string answer;
constexpr size_t longestAnswer = 128 * MiB;

int line(lua_State* state) {
    size_t size;
    const char* text = luaL_checklstring(state, 1, &size);
    if (answer.size() + size > longestAnswer)
        luaL_error(state, "too many changes in one step");
    answer.append(text, size).push_back('\n');
    return 0;
}

void openLibraries(lua_State* state) {
    luaL_openlibs(state);
    for (auto name : {"os", "debug", "getfenv", "setfenv"}) {
        lua_pushnil(state);
        lua_setglobal(state, name);
    }
}

// CPU seconds for the whole load, for the first step (every script starts), and
// for each later step.
constexpr int loadTime = 20, firstTime = 10, stepTime = 3;
lua_State* game;   // the program, null before it exists
lua_State* asking; // a separate stack, to call `place` while a script runs
int placeRef;

[[noreturn]] void stop(std::string_view reason) {
    std::string text = "fail\t";
    for (char c : reason)
        text += c == '\n' ? "\\n" : c == '\t' ? "\\t" : c == '\\' ? "\\\\" : std::string(1, c);
    text += "\n.\n";
    std::fwrite(text.data(), 1, text.size(), stdout);
    std::fflush(stdout);
    _exit(3);
}

// Runs between two instructions of a script that has used all its time.
void overdue(lua_State* state, int gc) {
    if (gc >= 0) return;
    lua_callbacks(state)->interrupt = nullptr;
    std::string found;
    lua_Debug info;
    for (int level = 0; found.empty() && placeRef && lua_getinfo(state, level, "l", &info); ++level) {
        lua_getref(asking, placeRef);
        lua_pushinteger(asking, info.currentline);
        if (lua_pcall(asking, 1, 1, 0) == 0 && lua_isstring(asking, -1))
            found = lua_tostring(asking, -1);
        lua_settop(asking, 0);
    }
    stop((found.empty() ? std::string("the game") : found) +
         ": this code runs for too long without task.wait, the play is stopped");
}

// First ask the VM, so the answer names the script. A second alarm comes when
// one native call never returns to the VM.
volatile std::sig_atomic_t alarms;
void late(int) {
    if (game && !alarms) {
        alarms = 1;
        lua_callbacks(game)->interrupt = overdue;
        return;
    }
    constexpr char text[] = "fail\tthe game calculates for too long, the play is stopped\n.\n";
    ssize_t ignored = write(STDOUT_FILENO, text, sizeof(text) - 1);
    (void)ignored;
    _exit(3);
}

// Counts the time spent in this process only: waiting for an order is free.
void allow(int seconds) {
    itimerval timer{};
    timer.it_value.tv_sec = seconds;
    timer.it_interval.tv_sec = seconds ? 1 : 0;
    setitimer(ITIMER_PROF, &timer, nullptr);
    if (seconds) return;
    alarms = 0;
    if (game) lua_callbacks(game)->interrupt = nullptr;
}

std::string reasonOf(lua_State* state) {
    size_t size;
    const char* text = luaL_tolstring(state, -1, &size);
    return text ? std::string(text, size) : "unknown error";
}

void pushField(lua_State* state, std::string_view text) {
    std::string out;
    for (size_t i = 0; i < text.size(); ++i) {
        char c = text[i];
        if (c == '\\' && i + 1 < text.size()) {
            c = text[++i];
            c = c == 'n' ? '\n' : c == 't' ? '\t' : c;
        }
        out += c;
    }
    lua_pushlstring(state, out.data(), out.size());
}

int live() {
    char* text = nullptr;
    size_t room = 0;
    ssize_t got = getline(&text, &room, stdin);
    size_t size = 0;
    if (got <= 0 || std::sscanf(text, "program %zu", &size) != 1 || size > most.source)
        stop("expected: program BYTES, up to " + std::to_string(most.source / MiB) + " MiB");
    if (std::fread(source, 1, size, stdin) != size) return 1;
    if (!isSource({source, size})) stop("expected UTF-8 source");
    if (std::signal(SIGPROF, late) == SIG_ERR) return 1;
    allow(loadTime);
    size_t length = 0;
    char* code = luau_compile(source, size, nullptr, &length);
    std::free(source);
    lua_State* main = code ? lua_newstate(allocate, nullptr) : nullptr;
    if (!main) stop("not enough memory to read this game");
    openLibraries(main);
    asking = lua_newthread(main);
    lua_ref(main, -1);
    lua_pop(main, 1);
    game = main;
    luaL_sandbox(main);
    luaL_sandboxthread(main);
    lua_pushcfunction(main, line, "__bs_line");
    lua_setglobal(main, "__bs_line");
    int load = luau_load(main, "=Main", code, length, 0);
    std::free(code);
    if (load) stop("Luau compile: " + reasonOf(main));
    // The program answers with: order(verb, ...), step(seconds), place(line).
    if (lua_pcall(main, 0, 3, 0) != 0) stop(reasonOf(main));
    if (!lua_isfunction(main, 1) || !lua_isfunction(main, 2) || !lua_isfunction(main, 3))
        stop("this program cannot be played live");
    placeRef = lua_ref(main, 3);
    lua_settop(main, 2);
    allow(0);

    int seconds = firstTime;
    while ((got = getline(&text, &room, stdin)) > 0) {
        std::string_view rest(text, size_t(got));
        if (rest.back() == '\n') rest.remove_suffix(1);
        if (rest.empty()) continue;
        size_t cut = rest.find('\t');
        std::string_view verb = rest.substr(0, cut);
        rest = cut == std::string_view::npos ? std::string_view() : rest.substr(cut + 1);
        bool stepping = verb == "step";
        lua_pushvalue(main, stepping ? 2 : 1);
        int count = 0;
        if (!stepping) { pushField(main, verb); ++count; }
        while (!rest.empty() && count < 16) {
            cut = rest.find('\t');
            pushField(main, rest.substr(0, cut));
            ++count;
            rest = cut == std::string_view::npos ? std::string_view() : rest.substr(cut + 1);
        }
        allow(seconds);
        if (lua_pcall(main, count, 0, 0) != 0) stop(reasonOf(main));
        allow(0);
        if (!stepping) continue;
        seconds = stepTime;
        answer += ".\n";
        if (std::fwrite(answer.data(), 1, answer.size(), stdout) != answer.size() || std::fflush(stdout) != 0) return 1;
        // The first answer holds the whole world, the next ones are small.
        if (answer.capacity() > MiB) std::string().swap(answer);
        answer.clear();
    }
    return 0;
}

int run(size_t size, bool only) {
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
    openLibraries(state);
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
    int status = load ? 2 : only ? 0 : lua_pcall(state, 0, 0, 0) == 0 ? 0 : 3;
    if (status) {
        append(load ? "\nLuau compile: " : "\nLuau runtime: ", most.log - 64);
        if (lua_type(state, -1) == LUA_TSTRING) {
            size_t len;
            const char* reason = lua_tolstring(state, -1, &len);
            append({reason, len}, most.log - 64);
        } else {
            append("non-string error", most.log - 64);
        }
        append("\n", most.log - 64);
    }
    lua_close(state);
    return status;
}
} // namespace

int main(int argc, char** argv) {
    // `--live` and `--check` accept `--game` after them, for the same limits.
    std::string_view mode = argc > 1 ? argv[1] : "";
    bool playing = mode == "--live", checking = mode == "--check";
    if (playing || checking || mode == "--game") most = whole;
    if (!restrictProcess(playing)) {
        std::fputs("Luau: cannot establish resource limits\n", stderr);
        return 1;
    }
    source = static_cast<char*>(std::malloc(most.source + 1));
    logText = static_cast<char*>(std::malloc(most.log));
    updates = static_cast<double(*)[10]>(std::malloc(most.updates * sizeof(*updates)));
    if (!source || !logText || !updates) {
        std::fputs("Luau: not enough memory\n", stderr);
        return 1;
    }
    if (playing) {
        try {
            return live();
        } catch (const std::exception&) {
            stop("not enough memory for this game");
        }
    }
    size_t size = std::fread(source, 1, most.source + 1, stdin);
    if (std::ferror(stdin) || size > most.source || !isSource({source, size})) {
        std::fprintf(stderr, "Luau: expected UTF-8 source up to %zu MiB\n", most.source / MiB);
        return 1;
    }
    int result = 1;
    try {
        result = run(size, checking);
    } catch (const std::exception&) {
        append("\nLuau: compiler or VM limit exceeded\n", most.log - 64);
    }
    if (truncated) append("\n[output truncated]\n", most.log - 32);
    std::fwrite(logText, 1, logSize, stderr);
    if (result) return result;
    for (size_t i = 0; i < updateCount; ++i) {
        for (int j = 0; j < 10; ++j)
            if (std::printf("%.9g%c", updates[i][j], j == 9 ? '\n' : ' ') < 0)
                return 1;
    }
    return std::fflush(stdout) == 0 ? 0 : 1;
}
