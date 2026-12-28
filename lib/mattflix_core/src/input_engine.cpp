#include "mattflix_core/input_engine.h"

#include "mattflix_core/hid.h"
#include "mattflix_core/keymap.h"

namespace mattflix {
namespace {

bool keyCanRepeat(uint8_t key) {
  return isRepeatableAction(defaultRemoteActionForKey(key));
}

void emit(InputEngine::Event* out, size_t outMax, size_t* count, uint8_t key, bool pressed,
          bool repeat) {
  if (*count >= outMax) {
    return;
  }
  out[*count].key = key;
  out[*count].pressed = pressed;
  out[*count].repeat = repeat;
  ++*count;
}

}  // namespace

void InputEngine::reset() {
  for (Slot& slot : slots_) {
    slot = Slot{};
  }
}

size_t InputEngine::update(uint32_t nowMs, const uint8_t* keys, size_t count, Event* out,
                           size_t outMax) {
  for (Slot& slot : slots_) {
    slot.present = false;
  }

  for (size_t i = 0; i < count; ++i) {
    const uint8_t key = keys[i];
    if (key == 0) {
      continue;
    }
    Slot* slot = nullptr;
    for (Slot& candidate : slots_) {
      if (candidate.used && candidate.key == key) {
        slot = &candidate;
        break;
      }
    }
    if (slot == nullptr) {
      for (Slot& candidate : slots_) {
        if (!candidate.used) {
          candidate = Slot{};
          candidate.used = true;
          candidate.key = key;
          slot = &candidate;
          break;
        }
      }
    }
    if (slot != nullptr) {
      slot->present = true;
    }
  }

  size_t eventCount = 0;

  for (Slot& slot : slots_) {
    if (!slot.used) {
      continue;
    }

    if (slot.present) {
      slot.absent = false;

      if (!slot.down) {
        if (!slot.rawSeen) {
          slot.rawSeen = true;
          slot.firstSeenMs = nowMs;
        }
        if (static_cast<uint32_t>(nowMs - slot.firstSeenMs) >= config_.debounceMs) {
          slot.down = true;
          slot.lastRepeatMs = nowMs;
          slot.repeated = false;
          emit(out, outMax, &eventCount, slot.key, true, false);
        }
      }

      if (slot.down && keyCanRepeat(slot.key)) {
        const uint32_t threshold =
            slot.repeated ? config_.repeatIntervalMs : config_.repeatDelayMs;
        if (static_cast<uint32_t>(nowMs - slot.lastRepeatMs) >= threshold) {
          slot.repeated = true;
          slot.lastRepeatMs = nowMs;
          emit(out, outMax, &eventCount, slot.key, true, true);
        }
      }
      continue;
    }

    // Not present in this sample.
    slot.rawSeen = false;
    if (slot.down) {
      if (!slot.absent) {
        slot.absent = true;
        slot.absentSinceMs = nowMs;
      }
      if (static_cast<uint32_t>(nowMs - slot.absentSinceMs) >= config_.releaseMs) {
        const uint8_t releasedKey = slot.key;
        slot.down = false;
        slot.used = false;
        slot.key = 0;
        emit(out, outMax, &eventCount, releasedKey, false, false);
      }
    } else {
      slot.used = false;
      slot.key = 0;
    }
  }

  return eventCount;
}

}  // namespace mattflix
