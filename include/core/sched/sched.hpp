#pragma once

#include <functional>
#include <queue>

#include "common/defs.hpp"

struct AGB;

class Scheduler {
 public:
  enum class EventType { VBLANK, HBLANK_START, HBLANK_END };

  void schedule(EventType type, u64 when);
  bool step(AGB& agb);

 private:
  struct Event {
    EventType type;
    u64 timestamp;

    bool operator>(const Event& other) const { return timestamp > other.timestamp; }
  };

  std::priority_queue<Event, std::vector<Event>, std::greater<Event>> event_queue;
};
