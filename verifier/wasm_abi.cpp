// The verifier ABI v1 (docs/game-sdk-plan.md): no imports; exports memory, alloc, verify.
// verify returns (ptr << 32) | len of the JSON result in linear memory.
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>
#include "verify_core.h"

static std::string g_out;

extern "C" {
__attribute__((export_name("alloc"))) void* vf_alloc(uint32_t len) { return std::malloc(len ? len : 1); }
__attribute__((export_name("abi_version"))) uint32_t vf_abi() { return 1; }
__attribute__((export_name("verify"))) uint64_t vf_verify(const char* in, uint32_t len) {
    g_out = bubble::verifyJson(std::string(in, len));
    return ((uint64_t)(uintptr_t)g_out.data() << 32) | (uint32_t)g_out.size();
}
}

// No stdio in the sandbox: libc++abi's fatal-error printer would pull in fd_write. Trap instead.
extern "C" [[noreturn]] void __abort_message(const char*, ...) { __builtin_trap(); }
// libc++'s hardening hook, overridable by design; its default prints to stderr.
void std::__libcpp_verbose_abort(const char*, ...) noexcept { __builtin_trap(); }
// The few WASI calls libc's stdio links (snprintf shares code with file output) are defined here,
// so the module imports nothing. Nothing in the verifier writes to a file; if it ever did, it traps.
extern "C" {
int32_t __imported_wasi_snapshot_preview1_fd_write(int32_t, int32_t, int32_t, int32_t) { __builtin_trap(); }
int32_t __imported_wasi_snapshot_preview1_fd_close(int32_t) { __builtin_trap(); }
int32_t __imported_wasi_snapshot_preview1_fd_seek(int32_t, int64_t, int32_t, int32_t) { __builtin_trap(); }
}
