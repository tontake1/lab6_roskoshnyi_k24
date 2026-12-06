#include <coroutine>
#include <iostream>
#include <random>

struct Task {
    struct promise_type {
        Task get_return_object() { return {std::coroutine_handle<promise_type>::from_promise(*this)}; }
        std::suspend_always initial_suspend() noexcept { return {}; }
        std::suspend_always final_suspend() noexcept { return {}; }
        void return_void() {}
        void unhandled_exception() { throw; }
    };
    std::coroutine_handle<promise_type> h;
    Task(std::coroutine_handle<promise_type> h) : h(h) {}
    Task(const Task&) = delete;
    ~Task() { h.destroy(); }
};

// Контролер очікування: парне -> керування сопрограмі A, непарне -> відновлення поточної
struct Transfer {
    int n;
    std::coroutine_handle<> a;
    bool await_ready() const noexcept { return false; }
    std::coroutine_handle<> await_suspend(std::coroutine_handle<> self) const noexcept { return n % 2 ? self : a; }
    void await_resume() const noexcept {}
};

Task printer(const int& x) {  // сопрограма A
    for (;;) {
        std::cout << x << '\n';
        co_await std::suspend_always{};
    }
}

Task generator(int& x, std::coroutine_handle<> a) {
    std::mt19937 rng{std::random_device{}()};
    std::uniform_int_distribution<int> dist(1, 256);
    for (;;) co_await Transfer{x = dist(rng), a};
}

int main() {
    int x = 0;
    Task a = printer(x);
    Task g = generator(x, a.h);
    for (int i = 0; i < 10; ++i) g.h.resume();  // 10 парних чисел
}
