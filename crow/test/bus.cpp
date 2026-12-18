// Real RC1 receiver and foreground service, simulated unity/gate applets and Wire.
#define MULTIBOOT 1
#define USB_MIDI
#include "ii/QuadrantsIO.cpp"
#include <cstdio>
using namespace phz::ii;
int main() {
  I2C_Expansion = true;
  Settings s;
  s.enabled = true;
  Boot(s.Pack());
  Resume(true);
  auto& routes = bus.routes;
  assert(routes.bank.SetInputRange(0, Range::Bipolar5));
  assert(routes.Bind(0, 1) && routes.Bind(10, 2));
  assert(ChangeDirection(30, Direction::Output, false) && SetProducer(30, 3));
  assert(ChangeDirection(31, Direction::Output, false) && SetProducer(31, 1));
  unsigned count;
  while (scanf("%u",&count)==1) {
    uint8_t frame[7];
    assert(count == 3 || count == 7);
    for (unsigned i=0;i<count;++i) {
      unsigned b;
      assert(scanf("%u",&b)==1 && b<256);
      frame[i]=b;
    }
    Wire.send(frame,count);
    Service();
    if(count==3) {
      Wire.request();
      assert(!Wire.out[2] && !Wire.out[3]);
      printf("%d\n",int(int16_t((Wire.out[0]<<8)|Wire.out[1])));
    } else puts("ok");
    assert(routes.bank.Publish(31,1,routes.bank.InputValue(0)));
    assert(routes.bank.Publish(30,3,routes.bank.InputValue(1)>1536 ? 6*1536 : 0));
    fflush(stdout);
  }
}
