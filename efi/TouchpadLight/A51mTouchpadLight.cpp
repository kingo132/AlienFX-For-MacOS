#include <IOKit/IOService.h>
#include <IOKit/IOLib.h>
#include <IOKit/IOWorkLoop.h>
#include <IOKit/IOCommandGate.h>
#include <IOKit/IOTimerEventSource.h>
#include <IOKit/pwr_mgt/IOPM.h>
#include <libkern/c++/OSData.h>
#include <libkern/c++/OSDictionary.h>
#include "ECNotify.hpp"

class A51mTouchpadLight : public IOService {
    OSDeclareDefaultStructors(A51mTouchpadLight)
    IOWorkLoop *loop = nullptr;
    IOTimerEventSource *timer = nullptr;
    IOCommandGate *gate = nullptr;
    bool awake = true;
    bool stopping = false;
    unsigned attempts = 0;
    unsigned accepted = 0;
    static bool matchesFirmware();
    static void notify(OSObject *, IOTimerEventSource *);
    static IOReturn changePower(OSObject *, void *, void *, void *, void *);
public:
    bool start(IOService *) override;
    void stop(IOService *) override;
    void free() override;
    IOReturn setPowerState(unsigned long, IOService *) override;
};

OSDefineMetaClassAndStructors(A51mTouchpadLight, IOService)

struct ECOnlyPort {
    unsigned char readStatus() {
        unsigned char value;
        asm volatile("inb %1, %0" : "=a"(value) : "Nd"((unsigned short)0x6c) : "memory");
        return value;
    }
    void writeCommand(unsigned char value) {
        asm volatile("outb %0, %1" : : "a"(value), "Nd"((unsigned short)0x6c) : "memory");
    }
    void writeData(unsigned char value) {
        asm volatile("outb %0, %1" : : "a"(value), "Nd"((unsigned short)0x68) : "memory");
    }
    void delay50us() { IODelay(50); }
};

bool A51mTouchpadLight::matchesFirmware() {
    // SMBIOS is spoofed on this Mac. Check the actual ACPI firmware instead.
    OSDictionary *matching = IOService::serviceMatching("AppleACPIPlatformExpert");
    if (!matching) return false;
    IOService *expert = IOService::copyMatchingService(matching);
    matching->release();
    if (!expert) return false;
    OSObject *object = expert->copyProperty("ACPI Tables");
    expert->release();
    OSDictionary *tables = OSDynamicCast(OSDictionary, object);
    OSData *dsdt = tables ? OSDynamicCast(OSData, tables->getObject("DSDT")) : nullptr;
    bool match = false;
    if (dsdt && dsdt->getLength() == 296525) {
        const unsigned char *p = static_cast<const unsigned char *>(dsdt->getBytesNoCopy());
        match = !memcmp(p, "DSDT", 4) && !memcmp(p + 10, "ALWARE", 6) &&
                !memcmp(p + 16, "ALIENWRE", 8) && p[24] == 0x09 &&
                p[25] == 0x20 && p[26] == 0x07 && p[27] == 0x01;
    }
    if (object) object->release();
    return match;
}

bool A51mTouchpadLight::start(IOService *provider) {
    if (!matchesFirmware() || !IOService::start(provider)) return false;
    loop = IOWorkLoop::workLoop();
    gate = IOCommandGate::commandGate(this, changePower);
    timer = IOTimerEventSource::timerEventSource(this, notify);
    if (!gate || !loop || !timer || loop->addEventSource(gate) != kIOReturnSuccess ||
        loop->addEventSource(timer) != kIOReturnSuccess) return false;
    setProperty("Purpose", "Auto backlight enable-notification candidate; BIOS Auto unchanged");
    setProperty("LastResult", "waiting-for-touchpad-start");
    setProperty("Payload", 2, 32);
    PMinit();
    static IOPMPowerState states[2] = {
        {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
        {1, kIOPMDeviceUsable, kIOPMPowerOn, kIOPMPowerOn, 0, 0, 0, 0, 0, 0, 0, 0}
    };
    registerPowerDriver(this, states, 2);
    provider->joinPMtree(this);
    // Runs after RMI's normal setup, not in an input/interrupt callback.
    gate->runAction(changePower, reinterpret_cast<void *>(3));
    registerService();
    return true;
}

void A51mTouchpadLight::notify(OSObject *owner, IOTimerEventSource *) {
    auto *self = OSDynamicCast(A51mTouchpadLight, owner);
    if (!self || !self->awake || self->stopping) return;
    ECOnlyPort port;
    auto result = AFXEC::enableTouchpad(port);
    ++self->attempts;
    if (result == AFXEC::Result::Accepted) ++self->accepted;
    self->setProperty("Attempts", self->attempts, 32);
    self->setProperty("AcceptedNotifications", self->accepted, 32);
    self->setProperty("LastResult", AFXEC::name(result));
    IOLog("A51mTouchpadLight: %s (attempt %u)\n", AFXEC::name(result), self->attempts);
    // One bounded attempt per start/wake. No background polling or retries.
}

IOReturn A51mTouchpadLight::changePower(OSObject *owner, void *argument, void *, void *, void *) {
    auto *self = OSDynamicCast(A51mTouchpadLight, owner);
    if (!self || self->stopping) return kIOReturnSuccess;
    uintptr_t state = reinterpret_cast<uintptr_t>(argument);
    if (state == 2) {
        self->stopping = true;
        self->timer->cancelTimeout();
    } else if (state == 3) {
        if (self->awake) self->timer->setTimeoutMS(2000);
    } else {
        bool next = state != 0;
        if (!next) self->timer->cancelTimeout();
        else if (!self->awake) self->timer->setTimeoutMS(2000);
        self->awake = next;
    }
    return kIOReturnSuccess;
}

IOReturn A51mTouchpadLight::setPowerState(unsigned long state, IOService *) {
    if (gate) gate->runAction(changePower, reinterpret_cast<void *>(state ? 1 : 0));
    return IOPMAckImplied;
}

void A51mTouchpadLight::stop(IOService *provider) {
    gate->runAction(changePower, reinterpret_cast<void *>(2));
    PMstop();
    loop->removeEventSource(timer);
    loop->removeEventSource(gate);
    IOService::stop(provider);
}

void A51mTouchpadLight::free() {
    if (timer) {
        timer->cancelTimeout();
        if (timer->getWorkLoop()) timer->getWorkLoop()->removeEventSource(timer);
        timer->release();
    }
    if (gate) {
        if (gate->getWorkLoop()) gate->getWorkLoop()->removeEventSource(gate);
        gate->release();
    }
    if (loop) loop->release();
    IOService::free();
}
