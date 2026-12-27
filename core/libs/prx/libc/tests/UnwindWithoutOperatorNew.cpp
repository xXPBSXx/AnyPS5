#include <atomic>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <new>

static std::atomic<bool> failNext{false};

static void* Allocate(std::size_t bytes) {
    if (failNext.exchange(false)) throw std::bad_alloc();
    if (void* pointer = std::malloc(bytes != 0 ? bytes : 1)) return pointer;
    throw std::bad_alloc();
}

void* operator new(std::size_t bytes) { return Allocate(bytes); }
void* operator new[](std::size_t bytes) { return Allocate(bytes); }
void operator delete(void* pointer) noexcept { std::free(pointer); }
void operator delete[](void* pointer) noexcept { std::free(pointer); }
void operator delete(void* pointer, std::size_t) noexcept { std::free(pointer); }
void operator delete[](void* pointer, std::size_t) noexcept { std::free(pointer); }

static void Require(bool value, const char* message) {
    if (value) return;
    std::fprintf(stderr, "UnwindWithoutOperatorNew: %s\n", message);
    std::abort();
}

[[gnu::noinline]] static void Throw(int value) {
    throw value;
}

static int Catch(int value) {
    try {
        Throw(value);
    } catch (int caught) {
        return caught;
    }
    return 0;
}

int main() {
    for (int round = 1; round <= 2; ++round) {
        failNext.store(true);
        const int caught = Catch(round);
        const bool untouched = failNext.exchange(false);
        Require(caught == round, "the thrown value was not caught");
        Require(untouched, "delivering the exception called operator new");
    }
}
