#include "bltrim/patches.h"

#include "blcore/blcore.h"
#include "blcore/api/protected_memory.h"
#include "blcore/util/hook.h"
#include "blcore/util/logging.h"
#include "blcore/util/sigscan.h"

#include <libhat.hpp>

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>

#include <algorithm>
#include <cstddef>

namespace bltrim {

namespace hook = blcore::hook;
namespace sigscan = blcore::sigscan;

namespace {

using CreateThreadFn = HANDLE(WINAPI*)(
    LPSECURITY_ATTRIBUTES attributes,
    SIZE_T stack_size,
    LPTHREAD_START_ROUTINE start,
    LPVOID parameter,
    DWORD flags,
    LPDWORD thread_id
);

CreateThreadFn _fn_create_thread{nullptr};
void* _runnable_thread_proc{nullptr};
SIZE_T _engine_stack_reserve{0};

HANDLE WINAPI create_thread_hook(
    LPSECURITY_ATTRIBUTES attributes,
    SIZE_T stack_size,
    LPTHREAD_START_ROUTINE start,
    LPVOID parameter,
    DWORD flags,
    LPDWORD thread_id
) {
    // if it is an FRunnableThread then use the original allocation sizes
    if (reinterpret_cast<void*>(start) == _runnable_thread_proc) {
        stack_size = std::max(stack_size, _engine_stack_reserve);
        flags |= STACK_SIZE_PARAM_IS_A_RESERVATION;
    }
    return _fn_create_thread(attributes, stack_size, start, parameter, flags, thread_id);
}

IMAGE_OPTIONAL_HEADER32& exe_optional_header() {
    auto* base = reinterpret_cast<std::byte*>(GetModuleHandleW(nullptr));
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    auto* nt = reinterpret_cast<IMAGE_NT_HEADERS32*>(base + dos->e_lfanew);
    return nt->OptionalHeader;
}

bool find_runnable_thread_proc() {
    // FRunnableThreadWin::Create
    constexpr auto RUNNABLE_CREATE_SIG = hat::compile_signature<
        " 8B 54 24 14"           // mov edx, [esp + 0x14] (StackSize)
        " 8B 44 24 18"           // mov eax, [esp + 0x18]
        " 81 EC 88 00 00 00"     // sub esp, 0x88
        " 53"                    // push ebx
        " 8B 9C 24 90 00 00 00"  // mov ebx, [esp + 0x90]
        " 55"                    // push ebp
        " 8B AC 24 A0 00 00 00"  // mov ebp, [esp + 0xa0]
        " 56"                    // push esi
        " 8B F1"                 // mov esi, ecx (this)
        " 8B 8C 24 A0 00 00 00"  // mov ecx, [esp + 0xa0]
        " 57"                    // push edi
        " 8D 7E 18"              // lea edi, [esi + 0x18] (&ThreadID)
        " 57"                    // push edi
        " 6A 00"                 // push 0 (flags)
        " 56"                    // push esi (parameter)
        " 68 ?? ?? ?? ??"        // push _ThreadProc
        " 52"                    // push edx (StackSize)
        " 6A 00"                 // push 0 (attributes)
        >();
    constexpr size_t THREAD_PROC_OPERAND{49};

    _runnable_thread_proc = sigscan::find_global<void>(
        "FRunnableThreadWin::_ThreadProc",
        RUNNABLE_CREATE_SIG,
        THREAD_PROC_OPERAND
    );
    return _runnable_thread_proc != nullptr;
}

bool hook_create_thread() {
    void* target{nullptr};
    const bool created = hook::create_export(
        L"kernel32",
        "CreateThread",
        &create_thread_hook,
        &_fn_create_thread,
        &target
    );
    if (!created || !hook::enable(target)) {
        BLCORE_ERROR("failed to hook CreateThread");
        return false;
    }

    BLCORE_INFO("hooked CreateThread at {}", target);
    return true;
}

bool lower_default_stack(uint32_t new_stack_size) {
    static_assert(
        offsetof(IMAGE_OPTIONAL_HEADER32, SizeOfStackCommit)
        == offsetof(IMAGE_OPTIONAL_HEADER32, SizeOfStackReserve) + sizeof(DWORD)
    );
    IMAGE_OPTIONAL_HEADER32& header = exe_optional_header();
    _engine_stack_reserve = header.SizeOfStackReserve;

    struct StackSizes {
        DWORD SizeOfStackReserve;
        DWORD SizeOfStackCommit;
    };

    const StackSizes sizes{
        .SizeOfStackReserve = new_stack_size,
        .SizeOfStackCommit = 64 * 1024,
    };

    const blcore::ApiResult result = blcore_write_protected_memory(
        &header.SizeOfStackReserve,
        reinterpret_cast<const uint8_t*>(&sizes),
        sizeof(sizes)
    );

    if (result != blcore::API_OK) {
        BLCORE_ERROR("failed to write the exe's stack sizes");
        return false;
    }

    BLCORE_INFO(
        "new threads reserve {} bytes of stack instead of {}, engine threads keep {}",
        new_stack_size,
        _engine_stack_reserve,
        _engine_stack_reserve
    );
    return true;
}

}  // namespace

bool install_thread_stack_limit(const Config& config) {
    if (!config.enable_stack_reserve_size()) {
        BLCORE_INFO("enable_stack_reserve_size is off in bltrim.toml");
        return true;
    }

    if (!find_runnable_thread_proc() || !hook_create_thread()) {
        return false;
    }
    return lower_default_stack(config.stack_reserve_size_mb() * 1024 * 1024);
}

}  // namespace bltrim
