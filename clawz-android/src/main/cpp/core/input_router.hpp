#pragma once

#include <cstddef>
#include <mutex>

namespace clawz {

enum class InputType { Touch, Key };

struct InputEvent {
    InputType type = InputType::Touch;
    int action = 0;
    int code = 0;
    int pointerId = 0;
    float x = 0.0f;
    float y = 0.0f;
    bool down = false;
    bool repeat = false;
};

class InputRouter {
public:
    static constexpr std::size_t Capacity = 128;
    void pushTouch(int action, int pointerId, float x, float y) noexcept;
    void pushKey(int keyCode, bool down, bool repeat) noexcept;
    std::size_t drain(InputEvent* output, std::size_t maximum) noexcept;
    std::size_t droppedEvents() const noexcept;

private:
    mutable std::mutex mutex_;
    InputEvent events_[Capacity]{};
    std::size_t head_ = 0;
    std::size_t size_ = 0;
    std::size_t dropped_ = 0;
    void push(const InputEvent& event) noexcept;
};

} // namespace clawz
