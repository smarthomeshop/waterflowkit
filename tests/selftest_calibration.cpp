#include <cassert>
#include <cmath>

static bool matches(float raw, float factor, float offset, float actual) {
  const float expected = (raw * factor) * offset;
  return std::isfinite(expected) && factor > 0 && offset > 0 &&
         std::fabs(actual - expected) <= 0.0001f;
}

int main() {
  const float raw = 50000.0f;
  const float factor = 0.037037f;
  const float offset = 0.95f;
  const float published = (raw * factor) * offset;
  assert(std::fabs(raw * (factor * offset) - published) > 0.0001f);
  assert(matches(raw, factor, offset, published));
  assert(matches(10000000.0f, factor, offset, (10000000.0f * factor) * offset));
  assert(matches(raw, factor, 1.0f, raw * factor));
  assert(!matches(raw, factor, offset, published + 0.01f));
  assert(!matches(raw, factor, offset, NAN));
  assert(!matches(raw, factor, NAN, published));
  assert(!matches(raw, factor, -offset, -published));
  assert(!matches(raw, 0, offset, 0));
}
