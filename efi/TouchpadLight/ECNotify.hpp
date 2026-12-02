// Fixed Area-51m R2 touchpad enable notification. No arbitrary EC access.
#pragma once

namespace AFXEC {
enum class Result { Accepted, PortAbsent, BusyBeforeCommand, CommandTimeout, DataTimeout, CleanupTimeout };

template <typename Port> Result enableTouchpad(Port &port) {
    // Conservative finite wait. Never drain the output buffer or touch 60/64.
    auto wait = [&](unsigned char mask) {
        for (unsigned i = 0; i < 100; ++i) {
            unsigned char status = port.readStatus();
            if (status == 0xff) return -1;
            if (!(status & mask)) return 1;
            port.delay50us();
        }
        return 0;
    };
    int ready = wait(0x82);
    if (ready < 0) return Result::PortAbsent;
    if (!ready) return Result::BusyBeforeCommand;
    port.writeCommand(0x97);
    if (wait(0x02) != 1) return Result::CommandTimeout;
    port.writeData(0x02); // Synaptics RMIHID state 0: touchpad enabled.
    if (wait(0x02) != 1) return Result::DataTimeout;
    port.writeCommand(0xff); // Dell's documented RGB busy-state cleanup.
    if (wait(0x02) != 1) return Result::CleanupTimeout;
    return Result::Accepted;
}

inline const char *name(Result r) {
    switch (r) {
        case Result::Accepted: return "notification-accepted-light-unverified";
        case Result::PortAbsent: return "port-absent";
        case Result::BusyBeforeCommand: return "busy-before-command-no-write";
        case Result::CommandTimeout: return "command-timeout-no-further-write";
        case Result::DataTimeout: return "data-timeout-no-further-write";
        case Result::CleanupTimeout: return "cleanup-timeout";
    }
    return "unknown";
}
}
