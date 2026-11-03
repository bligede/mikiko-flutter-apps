#pragma once
#include <stdint.h>

// UI state is retained by its owner. The first input after idle is wake-only.
class IdleFace {
 public:
  explicit IdleFace(uint32_t timeout=60000) : timeout_(timeout) {}
  void reset(uint32_t now) { lastInput_=now;startedAt_=now;active_=false; }
  bool input(uint32_t now) {
    const bool consumed=active_;active_=false;lastInput_=now;return consumed;
  }
  bool poll(uint32_t now,bool busy=false) {
    if(busy) { if(!active_) lastInput_=now;return false; }
    if(active_ || static_cast<uint32_t>(now-lastInput_)<timeout_) return false;
    active_=true;startedAt_=now;return true;
  }
  bool active() const { return active_; }
  uint32_t elapsed(uint32_t now) const { return static_cast<uint32_t>(now-startedAt_); }
  uint32_t idleMs(uint32_t now) const { return static_cast<uint32_t>(now-lastInput_); }
 private:
  uint32_t timeout_,lastInput_=0,startedAt_=0;
  bool active_=false;
};
