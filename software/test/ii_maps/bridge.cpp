// Host-only stand-ins for the platform API. Exercise the actual callbacks,
// foreground consumer, selector and preset hooks in one translation unit.
#define MULTIBOOT 1
#define USB_MIDI
#include "ii/QuadrantsIO.cpp"
#include <cstdio>
using namespace phz::ii;

static void setup() {
  Settings opt;
  opt.enabled = true;
  Boot(opt.Pack());
  assert(!Wire.address && !Wire.receive && !Wire.request);
  I2C_Expansion = true;
  Boot(0);
  assert(!Wire.address && !Wire.receive && !Wire.request);
  Boot(opt.Pack());
  assert(Wire.address == 69 && Wire.receive && Wire.request);
  Resume(true);
  assert(SelectInput(&HS::cvmap[0], false, 1, true));
  assert(ChangeDirection(31, Direction::Output, false));
  assert(SetProducer(31, 1));
}
static void transaction(const uint8_t* bytes, size_t n) {
  Wire.send(bytes, n);
  Service();
  // A unity pass-through stands in for the physical applet and DAC.
  auto& r = bus.routes;
  if (bus.open && r.outputs[0]) r.bank.Publish(r.outputs[0] - 1, 1, r.bank.InputValue(0));
}
int main(int argc, char**) {
  setup();
  if (argc > 1) {
    unsigned n = 0;
    while (scanf("%u", &n) == 1) {
      assert(n <= 9);
      uint8_t frame[9];
      for (unsigned i = 0; i < n; ++i) {
        unsigned v;
        assert(scanf("%u", &v) == 1 && v < 256);
        frame[i] = v;
      }
      transaction(frame, n);
      if (n == 3) {
        Wire.request();
        assert(Wire.out[2] == 0 && Wire.out[3] == 0);
        printf("%d\n", int(int16_t((Wire.out[0] << 8) | Wire.out[1])));
      } else puts("ok");
      fflush(stdout);
    }
    return 0;
  }
  assert(!SelectInput(&HS::trigmap[0], false, 1, true));
  assert(!ChangeDirection(0, Direction::Off, false));
  assert(SelectInput(&HS::trigmap[7], true, 1, true));
  assert(bus.routes.Users(1) == 0x8001);
  assert(ChangeDirection(30, Direction::Output, false));
  assert(!SetProducer(30, 1));
  assert(Binding(&HS::trigmap[7], true) == 1);
  for (int id = 0; id < 32; ++id) Save(id);
  assert(PhzConfig::storage.size() == 32 * 7);
  ScanBank();
  const uint8_t data[] = {3, 0, 1, 0, 0, 32, 0};
  const uint8_t query[] = {5, 0, 32};
  for (int id = 0; id < 32; ++id) {
    assert(Prepare(id));
    Commit();
    assert(Binding(&HS::cvmap[0], false) == 1);
    assert(bus.routes.bank.InputValue(0) == 0);
    transaction(data, sizeof data);
    assert(bus.routes.bank.InputValue(0) == 7680);
    Wire.send(query, 3);
    Wire.request();
    assert(Wire.out[0] == 32);
    Wire.send(data, 7);
    Wire.send(query, 3);
    assert(ChangeDirection(0, Direction::Off, true));
    Wire.request();
    assert(!bus.size && !Wire.out[0] && !bus.routes.Users(1));
  }
  PhzConfig::deleteKey(81);
  assert(!Prepare(0) && !bus.routes.Users(1));
  Resume(false);
  transaction(data, 7);
  Wire.send(query, 3);
  Wire.request();
  assert(!Wire.out[0] && !bus.size && !Binding(&HS::cvmap[0], false));
  Replace(Routes{});
  Save(31);
  assert(!IsTagged(31) && !PhzConfig::storage.count((31 << 11) | 80));
  puts(
    "PASS production Wire adapter with simulated bus, all 32 presets, save/clear, confirmation and suspension"
  );
}
