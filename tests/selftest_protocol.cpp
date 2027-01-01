#include "../components/shs_selftest/request_parser.h"
#include <cassert>
#include <string>

int main() {
  esphome::shs_selftest::RequestParser parser;
  int starts = 0, frames = 0;
  uint32_t now = 0;
  auto feed = [&](const std::string &bytes) {
    for (unsigned char byte : bytes)
      parser.feed(byte, now, [&] { ++starts; }, [&](auto, auto) { ++frames; });
  };
  feed("SHS_TEST/1 start waterflowkit-v2-wifi\n");
  assert(starts == 0);
  feed("SHS_TEST/1 start ABCDEF0123456789abcdef0123456789\n");
  feed("SHS_TEST/1 start 0123456789abcdef\n");
  assert(starts == 0);
  const std::string command = "SHS_TEST/1 start 0123456789abcdef0123456789abcdef\n";
  feed("IMPROV" + std::string({1, 3, static_cast<char>(command.size())}));
  now = 1500;
  feed(command + '\0');
  assert(starts == 0 && frames == 1);
  feed(command);
  feed(command);
  assert(starts == 1);
  feed("SHS_TEST/1 start fedcba9876543210fedcba9876543210\n");
  assert(starts == 2);

  using esphome::shs_selftest::observed_flow_pulses;
  assert(observed_flow_pulses(NAN, 5));
  assert(observed_flow_pulses(0, 5));
  assert(observed_flow_pulses(5, 6));
  assert(!observed_flow_pulses(NAN, NAN));
  assert(!observed_flow_pulses(NAN, 0));
  assert(!observed_flow_pulses(5, 0));
  assert(!observed_flow_pulses(5, 5));
  assert(!observed_flow_pulses(INFINITY, 5));
}
