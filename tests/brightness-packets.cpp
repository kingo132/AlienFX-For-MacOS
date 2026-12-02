#include "../AlienFxTest/AlienFX_SDK.h"
#include <cassert>
#include <cstdio>
#include <type_traits>
static std::vector<std::vector<uint8_t>> packets;
extern "C" IOReturn IOHIDDeviceSetReport(IOHIDDeviceRef device, IOHIDReportType type,
    CFIndex reportID, const uint8_t *report, CFIndex length) {
    assert(type == kIOHIDReportTypeOutput && reportID == 0 && length == 33);
    packets.emplace_back(report, report + length); return kIOReturnSuccess;
}
namespace AlienFX_SDK {
struct PacketTestAccess {
    static void attach(Functions &f) { f.devHandle = reinterpret_cast<IOHIDDeviceRef>(1); f.length = API_L_V4; }
};
}
int main() {
    static_assert(std::is_unsigned<AlienFX_SDK::BYTE>::value, "Protocol bytes must be unsigned");
    AlienFX_SDK::Functions f; AlienFX_SDK::PacketTestAccess::attach(f);
    const AlienFX_SDK::UCHAR touchpad[] = {1};
    int previous=101;
    for (int i=0;i<256;i++) {
        packets.clear(); assert(f.SetBrightnessForLights(i,touchpad,1));
        assert(packets.size()==2);
        auto &p=packets.back();
        assert(p[0]==3 && p[1]==0x26 && p[2]<=100 && p[2]<=previous);
        assert(p[3]==0 && p[4]==1 && p[5]==1);
        if(i==0) assert(p[2]==100);
        if(i==255) assert(p[2]==0);
        previous=p[2];
    }
    const AlienFX_SDK::UCHAR chassis[]={0,2,3,4};
    packets.clear(); assert(f.SetBrightnessForLights(240,chassis,4));
    const auto &p=packets.back();
    assert(p[4]==4 && p[5]==0 && p[6]==2 && p[7]==3 && p[8]==4);
    packets.clear(); assert(!f.SetBrightnessForLights(120,nullptr,1)); assert(packets.empty());
    puts("PASS 256 brightness packet values: valid range, monotonic, exact endpoints and touchpad-only addressing");
    puts("PASS separate chassis addressing and invalid input produces no HID write");
}
