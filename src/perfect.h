// The dodge at the very last moment (his yes, 2026-12-25; HD_PERFECT=0 plays without it). Whoever hops away while
// the blow is landing sees everything slow down for a moment, and the next attack within three seconds is a strong one.
// It makes watching the other side worth more than running in circles. Included by realtime.h, before strike().
static const bool perfectOn = !getenv("HD_PERFECT") || atoi(getenv("HD_PERFECT"));
static const float PERFECT_IN = .20f;    // the attack must be so close to its end when the hop begins
static const float PERFECT_HIT = 1.5f;   // what the answer is worth
struct Perfect { float slow = 0, sharp = 0; bool strong = false; };
static Perfect perfect;

static void perfectHop();   // in playstep.h: asked when a hop begins
static void perfectNow() {
  perfect.slow = .75f;
  perfect.sharp = 3;
  num(over(rt.me), "Perfect dodge", {.40f, .95f, 1.f}, 1.05f);
  rtSE(97);
  if (getenv("HD_RTDBG")) printf("perfect dodge, %.1f s into the fight\n", rt.t);
}
// The first attack begun in that time is the strong one, with all its hits; one that does no harm does not use it up.
static void perfectMove(bool harms) {
  if (!harms) return;
  perfect.strong = perfect.sharp > 0;
  perfect.sharp = 0;
}
static float perfectShare(bool mine) { return mine && perfect.strong ? PERFECT_HIT : 1; }
static float perfectPace() { return perfect.slow <= 0 ? 1 : perfect.slow > .2f ? .28f : .28f + .72f * (1 - perfect.slow / .2f); }
static void perfectStep(float real) { perfect.slow = std::max(0.f, perfect.slow - real); perfect.sharp = std::max(0.f, perfect.sharp - real); }
