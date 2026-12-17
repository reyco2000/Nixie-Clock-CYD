#pragma once
#include <stdint.h>

enum class AttemptState { Idle, Running, Succeeded, Failed };

// Succeeded and Failed are each reported once, then the attempt is Idle.
class ConnectAttempt {
 public:
  explicit ConnectAttempt(uint32_t timeoutMs) : timeoutMs(timeoutMs) {}
  void start(uint32_t now) {
    running = true;
    since = now;
  }
  void cancel() { running = false; }
  bool active() const { return running; }
  AttemptState poll(bool linkUp, uint32_t now) {
    if (!running) return AttemptState::Idle;
    if (linkUp) {
      running = false;
      return AttemptState::Succeeded;
    }
    if (now - since >= timeoutMs) {
      running = false;
      return AttemptState::Failed;
    }
    return AttemptState::Running;
  }

 private:
  uint32_t timeoutMs, since = 0;
  bool running = false;
};
