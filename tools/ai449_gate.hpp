// FlitzSound - lossless sound compression and media player.
// Copyright (C) 2026 Stratos (strmt7)
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Shared gate primitives for the corpus-449 tools
// (docs/AI_CORPUS449_FREEZE.md sections 9.8, 9.11, 9.14.2,
// 9.15.2, 9.16). Class (A): authored inert/uncompiled in
// wave 37 (tools are outside CMake); no smoke has run.
// Scope pinned section 9.16: primitives only -- canonical
// JSON string/array encoding, SHA-256 of bytes/files via the
// core hash header, linkat write-once streaming writer,
// build-flags macro parsing, env capture. Manifest/access/
// capture writers are I4 authoring and are NOT here; this
// header alone is never the sole gate check (section 9.11).
// POSIX assumed (linkat/fsync, section 9.16).
#pragma once

#include <cerrno>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <fstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#include "flitzsound/hash.hpp"

namespace flitzsound::ai449 {

[[noreturn]] inline void gate_fail(const std::string& what) {
    throw std::runtime_error("ai449 gate: " + what);
}

// Canonical JSON string (section 9.8): escape only '"', '\\',
// and controls < 0x20 (\b \f \n \r \t, else \u00xx lowercase
// hex); '/' unescaped; non-ASCII raw UTF-8. Invalid UTF-8 is
// rejected.
inline std::string canonical_json_string(const std::string& s) {
    static const char* hex = "0123456789abcdef";
    std::string out = "\"";
    for (size_t i = 0; i < s.size();) {
        const unsigned char c = static_cast<unsigned char>(s[i]);
        if (c < 0x80) {
            switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\b': out += "\\b"; break;
            case '\f': out += "\\f"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (c < 0x20) {
                    out += "\\u00";
                    out += hex[c >> 4];
                    out += hex[c & 15];
                } else {
                    out += static_cast<char>(c);
                }
            }
            ++i;
            continue;
        }
        // Validate one multi-byte UTF-8 sequence, copy raw.
        size_t len = 0;
        uint32_t cp = 0;
        if ((c & 0xE0) == 0xC0) { len = 2; cp = c & 0x1F; }
        else if ((c & 0xF0) == 0xE0) { len = 3; cp = c & 0x0F; }
        else if ((c & 0xF8) == 0xF0) { len = 4; cp = c & 0x07; }
        else gate_fail("invalid UTF-8 in JSON string");
        if (i + len > s.size()) gate_fail("invalid UTF-8 in JSON string");
        for (size_t j = 1; j < len; ++j) {
            const unsigned char cc =
                static_cast<unsigned char>(s[i + j]);
            if ((cc & 0xC0) != 0x80)
                gate_fail("invalid UTF-8 in JSON string");
            cp = (cp << 6) | (cc & 0x3F);
        }
        const uint32_t min_cp = len == 2 ? 0x80 : len == 3 ? 0x800 : 0x10000;
        if (cp < min_cp || cp > 0x10FFFF ||
            (cp >= 0xD800 && cp <= 0xDFFF))
            gate_fail("invalid UTF-8 in JSON string");
        out.append(s, i, len);
        i += len;
    }
    out += '"';
    return out;
}

// Canonical JSON array of strings, compact, no trailing LF
// (callers add the single final LF where section 9.8 applies).
inline std::string canonical_json_string_array(
    const std::vector<std::string>& items) {
    std::string out = "[";
    for (size_t i = 0; i < items.size(); ++i) {
        if (i) out += ',';
        out += canonical_json_string(items[i]);
    }
    out += ']';
    return out;
}

inline std::string sha256_hex(const uint8_t* data, size_t size) {
    Sha256 h;
    h.update(data, size);
    const auto digest = h.finish();
    static const char* hex = "0123456789abcdef";
    std::string out;
    out.reserve(64);
    for (uint8_t b : digest) {
        out += hex[b >> 4];
        out += hex[b & 15];
    }
    return out;
}

inline std::string sha256_file_hex(const std::string& path,
                                   uint64_t& bytes_out) {
    std::ifstream in(path, std::ios::binary);
    if (!in) gate_fail("cannot open for hash: " + path);
    Sha256 h;
    bytes_out = 0;
    char buf[65536];
    while (in) {
        in.read(buf, sizeof(buf));
        const std::streamsize got = in.gcount();
        if (got > 0) {
            h.update(reinterpret_cast<const uint8_t*>(buf),
                     static_cast<size_t>(got));
            bytes_out += static_cast<uint64_t>(got);
        }
    }
    if (in.bad()) gate_fail("hash read failed: " + path);
    const auto digest = h.finish();
    static const char* hex = "0123456789abcdef";
    std::string out;
    out.reserve(64);
    for (uint8_t b : digest) {
        out += hex[b >> 4];
        out += hex[b & 15];
    }
    return out;
}

// Build-flags macro (sections 9.14.2, 9.15.2): the tool's
// // Build: line sets FLITZSOUND_AI449_BUILD_FLAGS to a string
// literal of exact compile flags; recorded whitespace-split.
// Each flag must contain no whitespace, quote, or backslash
// (whitespace-split exact); empty macro aborts. Callers in
// gate mode abort before opening any input if this throws or
// the macro is absent (absent is a compile-time #error at the
// call site, section 9.16).
inline std::vector<std::string> parse_build_flags(const char* macro) {
    if (!macro) gate_fail("build-flags macro absent");
    std::vector<std::string> flags;
    std::string cur;
    auto flush = [&] {
        if (!cur.empty()) {
            flags.push_back(cur);
            cur.clear();
        }
    };
    for (const char* p = macro; *p; ++p) {
        const char c = *p;
        if (c == ' ' || c == '\t') {
            flush();
        } else if (c == '"' || c == '\\' || c == '\n' || c == '\r') {
            gate_fail("build flag contains quote/backslash/control");
        } else {
            cur += c;
        }
    }
    flush();
    if (flags.empty()) gate_fail("build-flags macro empty");
    // Exactness: re-joining with single spaces must reproduce
    // the macro, so no leading/trailing/double whitespace.
    std::string joined;
    for (size_t i = 0; i < flags.size(); ++i) {
        if (i) joined += ' ';
        joined += flags[i];
    }
    if (joined != macro) gate_fail("build-flags macro not exact-split");
    return flags;
}

// Env capture: exactly the 13 section 9.8 keys, in that order.
// Unset is null (present=false), set-empty is "".
struct EnvEntry {
    const char* key;
    bool present;
    std::string value;
};

inline std::vector<EnvEntry> capture_env() {
    static const char* keys[] = {
        "WAVE3_DUMP", "WAVE3_LEAVES", "WAVE3_DUMP_ALL",
        "WAVE3_EXPORT_TABLES", "OMP_NUM_THREADS", "OMP_SCHEDULE",
        "OMP_DYNAMIC", "OMP_PROC_BIND", "OMP_PLACES",
        "PYTHONHASHSEED", "TZ", "LANG", "LC_ALL",
    };
    std::vector<EnvEntry> out;
    for (const char* k : keys) {
        const char* v = std::getenv(k);
        out.push_back({k, v != nullptr, v ? v : ""});
    }
    return out;
}

inline std::string utc_timestamp_now() {
    const std::time_t t = std::time(nullptr);
    std::tm tm{};
    if (!gmtime_r(&t, &tm)) gate_fail("gmtime failed");
    char buf[32];
    if (std::strftime(buf, sizeof(buf), "%Y%m%dT%H%M%SZ", &tm) == 0)
        gate_fail("timestamp format failed");
    return buf;
}

inline bool path_exists(const std::string& path) {
    struct stat st {};
    return ::stat(path.c_str(), &st) == 0;
}

inline bool is_regular_file(const std::string& path) {
    struct stat st {};
    return ::stat(path.c_str(), &st) == 0 && S_ISREG(st.st_mode);
}

inline std::string parent_dir_of(const std::string& path) {
    const size_t slash = path.rfind('/');
    if (slash == std::string::npos) return ".";
    if (slash == 0) return "/";
    return path.substr(0, slash);
}

inline std::string base_name_of(const std::string& path) {
    const size_t slash = path.rfind('/');
    return slash == std::string::npos ? path : path.substr(slash + 1);
}

inline void fsync_dir(const std::string& dir) {
    const int fd = ::open(dir.c_str(), O_RDONLY);
    if (fd < 0) gate_fail("cannot open directory for fsync: " + dir);
    if (::fsync(fd) != 0) {
        const int e = errno;
        ::close(fd);
        gate_fail("directory fsync failed: " + dir + ": " +
                  std::strerror(e));
    }
    ::close(fd);
}

// Streaming write-once writer (section 9.8 procedure, 9.16
// streaming form for large outputs): temp
// .<target>.tmp-<pid>-<random> in the target directory with
// O_EXCL, write, fsync file, linkat(temp, target, 0) which
// fails EEXIST if the target exists (never rename-over,
// truncate, or fall back), fsync directory, unlink temp,
// fsync directory again. Parent directory must already exist.
// If destroyed without commit(), the temp is renamed to
// <target>.partial-<UTC timestamp> (counter suffix on
// collision), preserved for audit, never silently deleted;
// the caller logs the partial path (I6: one stderr line,
// section 9.16 -- I6 writes no access entry).
class WriteOnceWriter {
  public:
    explicit WriteOnceWriter(std::string target)
        : target_(std::move(target)) {
        if (target_.empty() || base_name_of(target_).empty())
            gate_fail("write-once target empty");
        dir_ = parent_dir_of(target_);
        struct stat st {};
        if (::stat(dir_.c_str(), &st) != 0 || !S_ISDIR(st.st_mode))
            gate_fail("write-once parent directory missing: " + dir_);
        for (int attempt = 0; attempt < 100; ++attempt) {
            temp_ = dir_ + "/." + base_name_of(target_) + ".tmp-" +
                    std::to_string(static_cast<long long>(::getpid())) +
                    "-" + std::to_string(random_suffix());
            fd_ = ::open(temp_.c_str(), O_WRONLY | O_CREAT | O_EXCL, 0644);
            if (fd_ >= 0) return;
            if (errno != EEXIST) break;
        }
        gate_fail("cannot create write-once temp for: " + target_ +
                  ": " + std::strerror(errno));
    }

    WriteOnceWriter(const WriteOnceWriter&) = delete;
    WriteOnceWriter& operator=(const WriteOnceWriter&) = delete;

    ~WriteOnceWriter() {
        if (fd_ >= 0) ::close(fd_);
        if (!committed_ && !temp_.empty()) {
            // Best-effort partial preservation; never delete.
            std::string partial =
                target_ + ".partial-" + utc_timestamp_now();
            for (int i = 1; path_exists(partial); ++i)
                partial = target_ + ".partial-" + utc_timestamp_now() +
                          "-" + std::to_string(i);
            if (::rename(temp_.c_str(), partial.c_str()) == 0)
                partial_note() = partial;
        }
    }

    void write(const void* data, size_t size) {
        const char* p = static_cast<const char*>(data);
        while (size > 0) {
            const ssize_t n = ::write(fd_, p, size);
            if (n < 0) {
                if (errno == EINTR) continue;
                gate_fail("write-once write failed: " + target_ + ": " +
                          std::strerror(errno));
            }
            p += n;
            size -= static_cast<size_t>(n);
            bytes_ += static_cast<uint64_t>(n);
        }
    }

    void write(const std::string& s) { write(s.data(), s.size()); }

    uint64_t bytes_written() const { return bytes_; }
    const std::string& target() const { return target_; }
    // Path of the most recent preserved partial, set by the
    // destructor on destruction without commit().
    static std::string& partial_note() {
        static std::string note;
        return note;
    }

    void commit() {
        if (::fsync(fd_) != 0)
            gate_fail("write-once fsync failed: " + target_ + ": " +
                      std::strerror(errno));
        if (::close(fd_) != 0) {
            fd_ = -1;
            gate_fail("write-once close failed: " + target_ + ": " +
                      std::strerror(errno));
        }
        fd_ = -1;
        if (::linkat(AT_FDCWD, temp_.c_str(), AT_FDCWD,
                     target_.c_str(), 0) != 0)
            gate_fail("write-once linkat failed (target exists?): " +
                      target_ + ": " + std::strerror(errno));
        fsync_dir(dir_);
        if (::unlink(temp_.c_str()) != 0)
            gate_fail("write-once temp unlink failed: " + temp_);
        temp_.clear();
        fsync_dir(dir_);
        committed_ = true;
    }

    bool committed() const { return committed_; }

  private:
    static uint64_t random_suffix() {
        static uint64_t state =
            static_cast<uint64_t>(::getpid()) * 2654435761u +
            static_cast<uint64_t>(std::time(nullptr));
        state ^= state << 13;
        state ^= state >> 7;
        state ^= state << 17;
        return state;
    }

    std::string target_;
    std::string dir_;
    std::string temp_;
    int fd_ = -1;
    uint64_t bytes_ = 0;
    bool committed_ = false;
};

} // namespace flitzsound::ai449
