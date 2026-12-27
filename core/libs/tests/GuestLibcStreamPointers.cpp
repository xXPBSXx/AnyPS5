#include "prx/libc/include/Api.hpp"
#include "prx/libc/include/FileStream.hpp"
#include "tests/TemporaryFile.hpp"
#include <cerrno>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <exception>
#include <functional>
#include <string>
#include <string_view>

static int failures = 0;

static void Check(bool condition, std::string_view name, std::string_view detail) {
    if (condition) return;
    ++failures;
    std::fprintf(stderr, "%.*s: %.*s\n", static_cast<int>(name.size()), name.data(), static_cast<int>(detail.size()), detail.data());
    std::fflush(stderr);
}

static void ExpectFault(std::string_view name, const std::function<void()>& call) {
    errno = 77;
    try {
        call();
    } catch (const std::exception& error) {
        const std::string_view message = error.what();
        const bool faulted = message.starts_with(name) && message.find("faults on") != std::string_view::npos;
        Check(faulted && errno == 77, name, std::string("expected a guest fault, got the exception: ") + error.what());
        return;
    }
    Check(false, name, "expected a guest fault, got a return");
}

static void ExpectReturn(std::string_view name, long expected, const std::function<long()>& call) {
    errno = 77;
    try {
        const long result = call();
        Check(result == expected && errno == 77, name, "returned " + std::to_string(result) + ", errno " + std::to_string(errno));
    } catch (const std::exception& error) {
        Check(false, name, std::string("expected a return, got the exception: ") + error.what());
    }
}

static int PrintList(FileStream* stream, const char* format, ...) {
#ifdef _WIN32
    __builtin_sysv_va_list args;
    __builtin_sysv_va_start(args, format);
#else
    std::va_list args;
    va_start(args, format);
#endif
    const int result = vfprintf_nid_postfix(stream, format, reinterpret_cast<VaList*>(args));
#ifdef _WIN32
    __builtin_sysv_va_end(args);
#else
    va_end(args);
#endif
    return result;
}

static void CheckNullStream() {
    char line[8]{};
    int number = 0;
    std::int64_t position = 0;
    ExpectFault("fputs_nid_postfix", [] { fputs_nid_postfix("A", nullptr); });
    ExpectFault("fputc_nid_postfix", [] { fputc_nid_postfix('A', nullptr); });
    ExpectFault("fputc_nid_postfix", [] { putc_nid_postfix('A', nullptr); });
    ExpectFault("fgetc_nid_postfix", [] { fgetc_nid_postfix(nullptr); });
    ExpectFault("fgetc_nid_postfix", [] { getc_nid_postfix(nullptr); });
    ExpectFault("fgets_nid_postfix", [&] { fgets_nid_postfix(line, 4, nullptr); });
    ExpectFault("ungetc_nid_postfix", [] { ungetc_nid_postfix('A', nullptr); });
    ExpectFault("fseeko_nid_postfix", [] { fseek_nid_postfix(nullptr, 1, SEEK_SET); });
    ExpectFault("fseeko_nid_postfix", [] { fseeko_nid_postfix(nullptr, 1, SEEK_SET); });
    ExpectFault("ftello_nid_postfix", [] { ftell_nid_postfix(nullptr); });
    ExpectFault("ftello_nid_postfix", [] { ftello_nid_postfix(nullptr); });
    ExpectFault("rewind_nid_postfix", [] { rewind_nid_postfix(nullptr); });
    ExpectFault("ftello_nid_postfix", [&] { fgetpos_nid_postfix(nullptr, &position); });
    ExpectFault("fseeko_nid_postfix", [&] { fsetpos_nid_postfix(nullptr, &position); });
    ExpectFault("feof_nid_postfix", [] { feof_nid_postfix(nullptr); });
    ExpectFault("clearerr_nid_postfix", [] { clearerr_nid_postfix(nullptr); });
    ExpectFault("setvbuf_nid_postfix", [] { setvbuf_nid_postfix(nullptr, nullptr, 2, 0); });
    ExpectFault("fprintf_nid_postfix", [] { fprintf_nid_postfix(nullptr, "%d", 7); });
    ExpectFault("vfprintf_nid_postfix", [] { PrintList(nullptr, "%d", 7); });
    ExpectFault("fscanf_nid_postfix", [&] { fscanf_nid_postfix(nullptr, "%d", &number); });
    ExpectFault("getc_unlocked_nid_postfix", [] { getc_unlocked_nid_postfix(nullptr); });
    ExpectFault("putc_unlocked_nid_postfix", [] { putc_unlocked_nid_postfix('A', nullptr); });
    ExpectReturn("ferror", 0, [] { return ferror_nid_postfix(nullptr); });
    ExpectReturn("fileno", -1, [] { return fileno_nid_postfix(nullptr); });
    ExpectReturn("fileno_unlocked", -1, [] { return fileno_unlocked_nid_postfix(nullptr); });
    ExpectReturn("ftrylockfile", 0, [] { return ftrylockfile_nid_postfix(nullptr); });
    ExpectReturn("_Lockfilelock", 0, [] { _Lockfilelock_nid_postfix(nullptr); return 0; });
    ExpectReturn("_Unlockfilelock", 0, [] { _Unlockfilelock_nid_postfix(nullptr); return 0; });
    ExpectReturn("flockfile", 0, [] { flockfile_nid_postfix(nullptr); return 0; });
    ExpectReturn("funlockfile", 0, [] { funlockfile_nid_postfix(nullptr); return 0; });
}

static void CheckPositions(FileStream* stream) {
    auto* const unmapped = reinterpret_cast<std::int64_t*>(std::uintptr_t{0x10});
    Check(fseek_nid_postfix(stream, 3, SEEK_SET) == 0, "fseek", "failed");
    ExpectReturn("fgetpos with a null position", 3, [&] { return fgetpos_nid_postfix(stream, nullptr); });
    ExpectFault("fgetpos_nid_postfix", [&] { fgetpos_nid_postfix(stream, unmapped); });
    ExpectFault("fsetpos_nid_postfix", [&] { fsetpos_nid_postfix(stream, unmapped); });
    ExpectReturn("ftell after fgetpos", 3, [&] { return ftell_nid_postfix(stream); });
    ExpectReturn("fsetpos with a null position", 0, [&] { return fsetpos_nid_postfix(stream, nullptr); });
    ExpectReturn("ftell after fsetpos", 0, [&] { return ftell_nid_postfix(stream); });
}

static void CheckUnmappedStream(FileStream* unmapped) {
    ExpectFault("ferror_nid_postfix", [&] { ferror_nid_postfix(unmapped); });
    ExpectFault("feof_nid_postfix", [&] { feof_nid_postfix(unmapped); });
    ExpectFault("clearerr_nid_postfix", [&] { clearerr_nid_postfix(unmapped); });
    ExpectFault("_Lockfilelock_nid_postfix", [&] { _Lockfilelock_nid_postfix(unmapped); });
    ExpectFault("ftrylockfile_nid_postfix", [&] { ftrylockfile_nid_postfix(unmapped); });
}

static void CheckUnmappedStreamReadDirectly(FileStream* unmapped) {
    ExpectFault("feof_unlocked_nid_postfix", [&] { feof_unlocked_nid_postfix(unmapped); });
    ExpectFault("ferror_unlocked_nid_postfix", [&] { ferror_unlocked_nid_postfix(unmapped); });
    ExpectFault("clearerr_unlocked_nid_postfix", [&] { clearerr_unlocked_nid_postfix(unmapped); });
    ExpectFault("fileno_unlocked_nid_postfix", [&] { fileno_unlocked_nid_postfix(unmapped); });
    ExpectFault("feof_unlocked_nid_postfix", [] { feof_unlocked_nid_postfix(nullptr); });
    ExpectFault("clearerr_unlocked_nid_postfix", [] { clearerr_unlocked_nid_postfix(nullptr); });
    ExpectReturn("ferror_unlocked", 0, [] { return ferror_unlocked_nid_postfix(nullptr); });
}

int main() {
    FileStream stream(TemporaryFile::Open());
    Check(fwrite_nid_postfix("12\n34\n", 1, 6, &stream) == 6 && fflush_nid_postfix(&stream) == 0, "fwrite", "failed");
    auto* const unmapped = reinterpret_cast<FileStream*>(std::uintptr_t{0x10});
    CheckNullStream();
    CheckPositions(&stream);
    CheckUnmappedStream(unmapped);
    CheckUnmappedStreamReadDirectly(unmapped);
    if (failures != 0) std::fprintf(stderr, "%d stream pointer checks failed\n", failures);
    return failures == 0 ? 0 : 1;
}
