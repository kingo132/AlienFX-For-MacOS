#include "../efi/TouchpadLight/ECNotify.hpp"
#include <cassert>
#include <cstdio>
#include <vector>
#include <utility>

struct FakePort {
    std::vector<unsigned char> status;
    std::vector<std::pair<char, unsigned char>> writes;
    unsigned reads = 0, delays = 0;
    unsigned char readStatus() { return status.at(reads < status.size() ? reads++ : status.size()-1); }
    void delay50us() { ++delays; }
    void writeCommand(unsigned char n) { writes.emplace_back('C', n); }
    void writeData(unsigned char n) { writes.emplace_back('D', n); }
};

int main() {
    using AFXEC::Result;
    FakePort ok{{0, 2, 0, 2, 0, 0}};
    assert(AFXEC::enableTouchpad(ok) == Result::Accepted);
    assert((ok.writes == std::vector<std::pair<char,unsigned char>>{{'C',0x97},{'D',2},{'C',0xff}}));
    assert(ok.delays == 2);
    FakePort absent{{0xff}};
    assert(AFXEC::enableTouchpad(absent) == Result::PortAbsent && absent.writes.empty());
    for (unsigned char busy : {2, 0x80, 0x82}) {
        FakePort p{{busy}};
        assert(AFXEC::enableTouchpad(p) == Result::BusyBeforeCommand);
        assert(p.writes.empty() && p.delays == 100);
    }
    FakePort command{{0, 2}};
    assert(AFXEC::enableTouchpad(command) == Result::CommandTimeout);
    assert(command.writes.size() == 1 && command.delays == 100);
    FakePort data{{0, 0, 2}};
    assert(AFXEC::enableTouchpad(data) == Result::DataTimeout);
    assert(data.writes.size() == 2 && data.delays == 100);
    FakePort cleanup{{0, 0, 0, 2}};
    assert(AFXEC::enableTouchpad(cleanup) == Result::CleanupTimeout);
    assert(cleanup.writes.size() == 3 && cleanup.delays == 100);
    puts("PASS EC enable notification: exact fixed writes, absent/busy port, bounded waits, stop on every timeout");
}
