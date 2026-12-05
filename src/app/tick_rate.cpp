// MODULE: app/tick_rate
// RESPONSIBILITY: Implementation of tick_milliseconds.
// DEPENDS ON: app/tick_rate.h
// EXPOSES: see tick_rate.h
#include "app/tick_rate.h"

namespace witty {

unsigned tick_milliseconds(bool animating) { return animating ? kAnimationTickMilliseconds : kIdleTickMilliseconds; }

}  // namespace witty
