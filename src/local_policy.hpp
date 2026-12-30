#pragma once
#include "lighting.hpp"
#include <windows.h>
namespace light {
constexpr bool writable(unsigned protection) {
    return protection == PAGE_READWRITE || protection == PAGE_EXECUTE_READWRITE;
}
constexpr bool complete(const void* dest, std::intptr_t capacity, std::intptr_t sizeOut, int phase) {
    return dest && capacity >= 4096 && capacity <= 512 * 1024 && capacity == sizeOut &&
           (phase == 2 || phase == 3);
}
constexpr Status applyPC(Span m, Audit& audit) {
    return edit(m, Policy::Four, audit);
}
} // namespace light
