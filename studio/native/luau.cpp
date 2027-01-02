// SPDX-License-Identifier: GPL-3.0-only
// One Linux process per Play. Only the editor supplies source on stdin.
// stdout is a numeric change list. Human-readable messages go to stderr.
// `--check` only compiles the program. `--live` keeps the game in memory and
// answers orders until stdin closes, see docs/PLAY.md.
// The simulator and a game stay compiled in luau-garde/, beside this program: see `Kept`.
#include <Luau/Parser.h>
#include <lua.h>
#include <luacode.h>
#include <lualib.h>

#include <algorithm>
#include <clocale>
#include <cmath>
#include <csignal>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <string>
#include <string_view>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <unistd.h>
#include <vector>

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
// computer must not stop a game that runs well.
constexpr Limits whole{24 * MiB, 65536, 256 * 1024, 640 * MiB, 2048 * MiB, 30, 120};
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

// The collector of Luau waits until the heap doubled: a game that holds 330 MiB would pass the
// limit with half of it free. From one half of the limit on, it starts at a quarter more, and
// near the limit everything free is given back at once. Done between two instructions of the VM.
lua_State* owner;
bool eager;
size_t nextSweep;
void sweep(lua_State* state, int gc) {
    if (gc >= 0) return;
    lua_callbacks(state)->interrupt = nullptr;
    if (!eager) {
        eager = true;
        lua_gc(state, LUA_GCSETGOAL, 125);
    }
    if (heapBytes < nextSweep) return;
    lua_gc(state, LUA_GCCOLLECT, 0);
    nextSweep = std::max(most.heap / 8 * 7, heapBytes + most.heap / 32);
}

// Count only allocations owned by the VM. RLIMIT_AS separately bounds the compiler.
void* allocate(void*, void* ptr, size_t oldSize, size_t size) {
    if (!ptr) oldSize = 0;
    if (size > most.heap - (heapBytes - oldSize)) {
        // Once: what stops here still has to say why.
        static bool full;
        if (!full && owner) most.heap += 32 * MiB;
        full = true;
        return nullptr;
    }
    void* memory = nullptr;
    if (size == 0)
        std::free(ptr);
    else if (!(memory = std::realloc(ptr, size)))
        return nullptr;
    heapBytes = heapBytes - oldSize + size;
    if (size && owner && heapBytes > most.heap / 2 && (!eager || heapBytes > nextSweep) && !lua_callbacks(owner)->interrupt) lua_callbacks(owner)->interrupt = sweep;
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

// To compile the simulator takes twenty times longer than to load it. The program of an
// existing game is the simulator, then the scripts and the map, then the play: the first
// two are the same from one play to the next, and stay compiled in luau-garde/, beside this
// program. Each part is a chunk of its own, on the lines of the whole program. When one cannot
// be read alone, the whole program is compiled, as any other, with its own errors.
struct Kept {
    std::string names, code;
};

uint64_t digest(std::string_view text) {
    constexpr uint64_t by = 0xff51afd7ed558ccdu;
    uint64_t sum = 0x9e3779b97f4a7c15u ^ text.size(), word;
    for (; text.size() >= 8; text.remove_prefix(8)) {
        std::memcpy(&word, text.data(), 8);
        sum = (sum ^ word) * by;
        sum ^= sum >> 32;
    }
    for (unsigned char c : text) sum = (sum ^ c) * by;
    return sum ^ sum >> 29;
}

std::string bytesOf(const std::string& path) {
    std::string out;
    std::FILE* file = std::fopen(path.c_str(), "rb");
    struct stat about;
    if (file && fstat(fileno(file), &about) == 0 && S_ISREG(about.st_mode) && about.st_size < off_t(64 * MiB)) {
        out.resize(size_t(about.st_size));
        if (std::fread(out.data(), 1, out.size(), file) != out.size()) out.clear();
    }
    if (file) std::fclose(file);
    return out;
}

// A file of luau-garde/ holds a source, and what it gives. All of the source is compared: no
// other one ever takes its place. `program` is the digest of this program: another Luau reads
// nothing of it. `sum` tells a file that was cut. No date, no path. Sixteen files of each kind
// at most: a new one takes the place of an old one. Where nothing can be written, nothing is kept.
struct Head {
    char magic[8];
    uint64_t program, source, names, code, sum;
};
constexpr char magic[8] = "BSLUAU1";

struct Shelf {
    std::string folder;
    uint64_t program = 0;

    Shelf() {
        char path[4096];
        ssize_t size = readlink("/proc/self/exe", path, sizeof(path));
        if (size <= 0 || size == ssize_t(sizeof(path))) return;
        std::string self(path, size_t(size));
        program = digest(bytesOf(self));
        folder = self.substr(0, self.rfind('/') + 1) + "luau-garde";
    }
    std::string place(const char* kind, std::string_view source) const {
        return folder + "/" + kind + "-" + std::to_string(digest(source) >> 60);
    }
    bool find(const char* kind, std::string_view source, Kept& out) const {
        if (folder.empty()) return false;
        std::string file = bytesOf(place(kind, source));
        Head head;
        if (file.size() < sizeof(head)) return false;
        std::memcpy(&head, file.data(), sizeof(head));
        std::string_view rest(file);
        rest.remove_prefix(sizeof(head));
        if (std::memcmp(head.magic, magic, sizeof(magic)) != 0 || head.program != program || head.source != source.size() ||
            head.source > rest.size() || head.names > rest.size() - head.source || head.code != rest.size() - head.source - head.names ||
            rest.substr(0, head.source) != source || digest(rest.substr(head.source)) != head.sum)
            return false;
        out.names = rest.substr(head.source, head.names);
        out.code = rest.substr(head.source + head.names);
        return true;
    }
    void keep(const char* kind, std::string_view source, const Kept& what) const {
        if (folder.empty() || source.size() > 4 * MiB) return;
        mkdir(folder.c_str(), 0777);
        std::string to = place(kind, source), part = to + "." + std::to_string(getpid());
        std::FILE* file = std::fopen(part.c_str(), "wb");
        if (!file) return;
        std::string given = what.names + what.code;
        Head head{{}, program, source.size(), what.names.size(), what.code.size(), digest(given)};
        std::memcpy(head.magic, magic, sizeof(magic));
        bool good = std::fwrite(&head, sizeof(head), 1, file) == 1 && std::fwrite(source.data(), 1, source.size(), file) == source.size() &&
                    std::fwrite(given.data(), 1, given.size(), file) == given.size();
        good = std::fclose(file) == 0 && good;
        // Several plays at once: each one sees a whole file, or none.
        if (!good || std::rename(part.c_str(), to.c_str()) != 0) std::remove(part.c_str());
    }
};

// Names, one after the other, each between two spaces.
bool holds(const std::string& names, std::string_view name) {
    return names.find(" " + std::string(name) + " ") != names.npos;
}

// The names of a list that are in another one.
std::vector<std::string> both(const std::string& some, const std::string& others) {
    std::vector<std::string> out;
    for (size_t at = 1, end; (end = some.find(' ', at)) != some.npos; at = end + 1)
        if (std::string name = some.substr(at, end - at); holds(others, name)) out.push_back(name);
    return out;
}

std::string compiled(const std::string& text) {
    size_t size = 0;
    char* code = luau_compile(text.data(), text.size(), nullptr, &size);
    // An error is a zero, then the reason.
    std::string out = code && size && code[0] ? std::string(code, size) : std::string();
    std::free(code);
    return out;
}

// What a source says of its names. `fixed`: those of its outer block that have their value for
// good once it ran. `moving`: those that one of its functions writes, such as the clock: another
// chunk would keep the first value. `free`: those that it uses and that are not its own.
// `written`: those of these that it writes.
struct Names : Luau::AstVisitor {
    std::string fixed = " ", moving = " ", free = " ", written = " ";
    bool read = false;
    size_t outer = 0;

    explicit Names(std::string_view source) {
        Luau::Allocator memory;
        Luau::AstNameTable table(memory);
        Luau::ParseResult all = Luau::Parser::parse(source.data(), source.size(), table, memory);
        read = all.errors.empty();
        if (!read) return;
        all.root->visit(this);
        std::vector<const char*> names;
        for (Luau::AstStat* stat : all.root->body) {
            if (auto* some = stat->as<Luau::AstStatLocal>()) for (Luau::AstLocal* local : some->vars) names.push_back(local->name.value);
            else if (auto* one = stat->as<Luau::AstStatLocalFunction>()) names.push_back(one->name->name.value);
        }
        outer = names.size();
        // Only those of the outer block matter to others.
        std::string outside = " ";
        for (const char* name : names) if (holds(moving, name) && !holds(outside, name)) add(outside, name);
        moving = outside;
        for (const char* name : names)
            if (!holds(moving, name) && !holds(fixed, name)) add(fixed, name);
    }
    static void add(std::string& to, const char* name) { (to += name) += ' '; }
    void writes(Luau::AstExpr* to) {
        auto* global = to->as<Luau::AstExprGlobal>();
        if (global && !holds(written, global->name.value)) add(written, global->name.value);
        auto* local = to->as<Luau::AstExprLocal>();
        if (local && local->upvalue && !holds(moving, local->local->name.value)) add(moving, local->local->name.value);
    }
    bool visit(Luau::AstStatAssign* stat) override {
        for (Luau::AstExpr* to : stat->vars) writes(to);
        return true;
    }
    bool visit(Luau::AstStatCompoundAssign* stat) override { return writes(stat->var), true; }
    bool visit(Luau::AstStatFunction* stat) override { return writes(stat->name), true; }
    bool visit(Luau::AstExprGlobal* global) override {
        if (!holds(free, global->name.value)) add(free, global->name.value);
        return true;
    }
};

// One part, on its own lines, with the names of the simulator that it uses. Nothing when it
// must be read with the simulator: a name that moves, or names of its own for what follows.
std::string partOf(std::string_view text, size_t from, size_t to, const std::string& fixed, const std::string& moving, const std::string& written, bool last) {
    std::string_view body = text.substr(from, to - from);
    Names names(body);
    if (!names.read || (!last && names.outer) || !both(names.free, moving).empty()) return {};
    std::string left, right;
    for (const std::string& name : both(names.free, fixed)) {
        (left += left.empty() ? "" : ",") += name;
        ((right += right.empty() ? "" : ",") += "__bs_names.") += name;
    }
    std::string out(size_t(std::count(text.begin(), text.begin() + ptrdiff_t(from), '\n')) - 1, '\n');
    if (!left.empty()) out += "local " + left + "=" + right;
    // Luau reads once, for a constant, a global that nothing writes in its chunk. This one is
    // never done, and leaves no code.
    left.clear();
    for (const std::string& name : both(names.free, written)) (left += left.empty() ? "" : ",") += name;
    if (!left.empty()) out += " if false then " + left + "=nil end";
    return (out += '\n') += body;
}

struct Program {
    std::vector<std::string> codes;

    explicit Program(std::string_view text) {
        // The servers of a cluster hold the simulator in a function.
        if (text.size() < 64 * 1024 || text.substr(0, 22) == "local function __keep(") return;
        constexpr std::string_view furnish = "\n__furnish()\n", probe = "\n;(function()\n";
        size_t game = std::min(text.find("\n__code("), text.find("\n__tree("));
        size_t map = game == text.npos ? game : text.find(furnish, game);
        if (map == text.npos) return;
        ++game;
        map += furnish.size() - 1;
        // The parts of the map come after, one call on each line, then what runs all this.
        size_t play = text.npos;
        for (std::string_view last : {"\n__run({", "\nreturn __"})
            if (play == text.npos || play < map) play = text.rfind(last);
        if (play == text.npos || play < map) return;
        // What a tool adds to look inside the simulator is read with it.
        size_t watch = std::min(text.find(probe, map), play);
        ++map, ++watch, ++play;
        Shelf shelf;
        Kept engine, scripts;
        std::string source(text.substr(0, game));
        std::string first = source + '\0' + std::string(text.substr(watch, play - watch));
        if (!shelf.find("moteur", first, engine)) {
            Names names(source);
            if (!names.read) return;
            source += "__bs_names={";
            for (const std::string& name : both(names.fixed, names.fixed)) source += name + "=" + name + ",";
            source += "}";
            if (watch < play) source.append("\n__bs_probe=function()\n").append(text.substr(watch, play - watch)).append("\nend");
            engine.names = names.fixed + "|" + names.moving + "|" + names.written;
            engine.code = compiled(source);
            if (engine.code.empty()) return;
            shelf.keep("moteur", first, engine);
        }
        size_t cut = engine.names.find('|');
        std::string fixed = engine.names.substr(0, cut), moving = engine.names.substr(cut + 1);
        cut = moving.find('|');
        std::string written = moving.substr(cut + 1);
        moving.resize(cut);
        // Kept by its text, and by the names that it was given.
        std::string second = std::string(text.substr(game, watch - game)) + '\0' + std::to_string(std::count(source.begin(), source.begin() + ptrdiff_t(game), '\n')) + engine.names;
        if (!shelf.find("jeu", second, scripts)) {
            std::string own = partOf(text, game, watch, fixed, moving, written, false);
            // Nothing is kept then too: it is known at once the next time.
            if (!own.empty()) scripts.code = compiled(own);
            shelf.keep("jeu", second, scripts);
        }
        if (scripts.code.empty()) return;
        std::string end = partOf(text, play, text.size(), fixed, moving, written, true);
        if (!end.empty()) end = compiled((watch < play ? "__bs_probe()" : "") + end);
        if (end.empty()) return;
        codes = {std::move(engine.code), std::move(scripts.code), std::move(end)};
    }
};

// What fills the memory, in the words of the simulator, when there is no more.
std::string heavy(lua_State* state, std::string reason) {
    if (reason.find("not enough memory") == reason.npos) return reason;
    owner = nullptr;
    lua_settop(state, 0);
    lua_gc(state, LUA_GCCOLLECT, 0);
    most.heap += 16 * MiB;
    lua_getglobal(state, "__heavy");
    if (lua_isfunction(state, -1) && lua_pcall(state, 0, 1, 0) == 0 && lua_isstring(state, -1))
        reason += std::string(": ") + lua_tostring(state, -1);
    return reason;
}

// Reads the whole program, which is then on the stack. 2: it cannot be read, and the reason is there.
int check(lua_State* state, std::string_view text) {
    size_t length = 0;
    char* code = luau_compile(text.data(), text.size(), nullptr, &length);
    int load = code ? luau_load(state, "=Main", code, length, 0) : 1;
    if (!code) lua_pushstring(state, "compiler allocation failed");
    std::free(code);
    return load ? 2 : 0;
}

// Reads and runs the program, with `results` on the stack. 3: it stopped, and the reason is there.
int start(lua_State* state, std::string_view text, int results) {
    owner = state;
    nextSweep = most.heap / 8 * 7;
    Program parts(text);
    if (parts.codes.empty()) {
        if (int wrong = check(state, text)) return wrong;
        return lua_pcall(state, 0, results, 0) == 0 ? 0 : 3;
    }
    for (std::string& code : parts.codes) {
        if (luau_load(state, "=Main", code.data(), code.size(), 0)) return 2;
        bool end = &code == &parts.codes.back();
        if (lua_pcall(state, 0, end ? results : 0, 0) != 0) return 3;
        std::string().swap(code);
    }
    return 0;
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
    lua_State* main = lua_newstate(allocate, nullptr);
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
    // The program answers with: order(verb, ...), step(seconds), place(line).
    if (int wrong = start(main, {source, size}, 3)) stop((wrong == 2 ? "Luau compile: " : "") + heavy(main, reasonOf(main)));
    std::free(source);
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
        if (lua_pcall(main, count, 0, 0) != 0) stop(heavy(main, reasonOf(main)));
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
    lua_State* state = lua_newstate(allocate, nullptr);
    if (!state) {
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

    int status = only ? check(state, {source, size}) : start(state, {source, size}, 0);
    if (status) {
        append(status == 2 ? "\nLuau compile: " : "\nLuau runtime: ", most.log - 64);
        if (lua_type(state, -1) == LUA_TSTRING) {
            size_t len;
            const char* reason = lua_tolstring(state, -1, &len);
            append(heavy(state, {reason, len}), most.log - 64);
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
