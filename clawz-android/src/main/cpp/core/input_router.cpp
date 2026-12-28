#include "input_router.hpp"

#include <algorithm>

namespace clawz {

void InputRouter::push(const InputEvent& event) noexcept {
    std::lock_guard<std::mutex> lock(mutex_);
    if (size_ == Capacity) {
        head_ = (head_ + 1) % Capacity;
        --size_;
        ++dropped_;
    }
    const std::size_t tail = (head_ + size_) % Capacity;
    events_[tail] = event;
    ++size_;
}

void InputRouter::pushTouch(int action, int pointerId, float x, float y) noexcept {
    InputEvent event;
    event.type = InputType::Touch;
    event.action = action;
    event.pointerId = pointerId;
    event.x = x;
    event.y = y;
    event.down = action == 0 || action == 5 || action == 2;
    push(event);
}

void InputRouter::pushKey(int keyCode, bool down, bool repeat) noexcept {
    InputEvent event;
    event.type = InputType::Key;
    event.code = keyCode;
    event.down = down;
    event.repeat = repeat;
    push(event);
}

std::size_t InputRouter::drain(InputEvent* output, std::size_t maximum) noexcept {
    if (output == nullptr || maximum == 0) return 0;
    std::lock_guard<std::mutex> lock(mutex_);
    const std::size_t count = std::min(size_, maximum);
    for (std::size_t i = 0; i < count; ++i) {
        output[i] = events_[head_];
        head_ = (head_ + 1) % Capacity;
    }
    size_ -= count;
    return count;
}

std::size_t InputRouter::droppedEvents() const noexcept {
    std::lock_guard<std::mutex> lock(mutex_);
    return dropped_;
}

} // namespace clawz
