# Area-51m R2 EC/WMI hotkey bridge

This is a machine-specific **candidate**. The source was checked against the live ALWARE/ALIENWRE DSDT of length 296525, OEM revision 0x01072009. Physical Fn+F1/F2/F11/F12 correspondence and wake behaviour still require a reboot and hardware tests. No driver binary is replaced.

`SSDT-AFXKEY.dsl` wraps the original `\_SB.PCI0.LPCB.EC0._Q0F`, snapshots its event flags, calls the original exactly once, then forwards events only under Darwin. Original Windows handling remains reachable. The firmware brightness methods `_Q11` and `_Q12` are not modified.

Required OpenCore ACPI patch: rename the single `5F 51 30 46 00` (`_Q0F` + method flags) occurrence to `58 51 30 46 00` (`XQ0F`). Restrict to TableSignature `DSDT`, OemTableId `ALIENWRE`, TableLength `296525`, Count `1`. Verify exactly one match against the running machine's exported DSDT before applying; do not blindly reuse after BIOS updates. Add `SSDT-AFXKEY.aml` to ACPI/Add.

Add the following to `VoodooPS2Keyboard.kext/Contents/Info.plist` → IOKitPersonalities → ApplePS2Keyboard → Platform Profile → Default → Custom ADB Map, preserving existing entries:

| Synthetic extended code | ADB code | macOS key | Firmware channel |
|---|---|---|---|
| e070 | 6a | F16 | OSDW 1 |
| e071 | 40 | F17 | OSDW 2 |
| e072 | 69 | F13 | OSDW 3, UBME |
| e073 | 69 | F13 | OSDW 5 |
| e074 | 6a | F16 | OSDW 6 |
| e075 | 4f | F18 | OSDW 4, radio |
| e076 | 50 | F19 | OSDW 3, UIED/UD6K/USLM |
| e077 | 5a | F20 | OSDW 3, UTPC/touchpad |

Each string uses `e070=6a` form. Notify values `0x0470`…`0x0477` tell VoodooPS2 to synthesize one extended make/break pair. F14/F15 are deliberately excluded because VoodooPS2 uses them for brightness. F13/F16 contain more than one unidentified firmware channel; do not assign destructive actions based only on those labels. F1/F2/F12 currently only need capture, so AlienFX records them without disconnecting graphics, toggling radio or launching other apps.

## Validation and rollback

Compile with `iasl -p SSDT-AFXKEY SSDT-AFXKEY.dsl`, validate the full candidate configuration with the matching OpenCore `ocvalidate`, and preserve copies of the previous config and keyboard Info.plist before installing. Restore those two files to remove the bridge; an unreferenced SSDT is not loaded. Keep private live config/SMBIOS data outside this repository.

After reboot, inspect `~/Library/Logs/AlienFX/status.json` and press each requested key separately. Confirm ordinary F9/F10 brightness remains working, Fn+F11 toggles touch movement/tapping/scrolling while an external mouse remains usable (physical buttons currently remain active on the A51m R2), and repeat after sleep/wake. Input Monitoring must belong to the current signed app.

## BIOS Auto touchpad light candidate

`TouchpadLight/` builds a separate `A51mTouchpadLight.kext`. It is an **unverified initialization candidate**, not a completed Auto implementation. It preserves BIOS Auto and the installed VoodooRMI 1.3.5/RMII2C driver. It does not claim that successfully sending a command means the light has illuminated.

Evidence checked on 2026-12-02:

- User reports Windows Auto lights the touchpad on finger contact, then extinguishes it when idle.
- The local Windows SYSTEM hive was read from a read-only NTFS mount. Its installed touchpad is `HID\\DELL099B&Col01`, `DellWPF_RMIHID_GROUP25_RMIHID_Inst`, Synaptics 19.5.17.18, using I2C HID. Its effective `Services\\SynTP\\Parameters\\KBCNotifyConfig` is `0x91`.
- The active macOS transport is **RMII2C**, vendor `0x06CB`, product `0x8495`, with VoodooRMI 1.3.5. It is not the SMBus transport; the upstream organization name VoodooSMBus must not be mistaken for the running transport.
- The installed Windows driver and Dell's 19.5.17.16 package contain an RMIHID enable/disable notification path: command `0x97`, enabled data `0x02`, disabled data `0x01`. For config `0x91`, it uses command/status port `0x6C` and data port `0x68`. The separate contact notification branch requires config bit `0x20`, which is absent in this machine's saved configuration. Therefore blindly adding per-contact `0x04/0x05` writes is not justified by that configuration.
- [Dell's official A02 driver](https://www.dell.com/support/home/en-us/drivers/driversdetails?driverid=hvgmx) addresses touchpad RGB failure. Its release notes describe the `0xFF` busy-state cleanup on the `68/6C` notification path. This is protocol evidence, not proof that missing notification is the sole cause on macOS.

The candidate sends only the fixed enable notification, followed by that cleanup, two seconds after start and after wake. It performs one bounded attempt per transition, with no periodic polling and no input capture. It checks the exact exported DSDT header/length/revision and Synaptics VID/PID before running. It uses a separate IOMatchCategory, does not open or replace the input driver, and exposes no arbitrary EC writes. It never accesses keyboard ports `60/64` or modifies BIOS Setup/NVRAM. An absent or busy port results in no write; any subsequent timeout stops further writes. Serialization is on a dedicated workloop/command gate.

Build with XcodeGen, Xcode, and MacKernelSDK:

```sh
AFX_KERNEL_SDK=/absolute/path/to/MacKernelSDK zsh efi/TouchpadLight/build.sh
```

Load `A51mTouchpadLight.kext` after `RMII2C.kext` in OpenCore Kernel/Add. Inspect with `ioreg -r -c A51mTouchpadLight -d 1 -l`. `LastResult=notification-accepted-light-unverified` reports only transport completion. Unit tests exercise the production notification routine with fake ports and do not execute hardware I/O.

Hardware acceptance still required: keep BIOS Auto, touch the pad, leave it idle, adjust AlienFX touchpad brightness (including zero), and repeat after sleep/wake. Also check the already installed Fn-key bridge. If the light stays dark, inspect the result before changing any parameters; do not scan EC commands. Removing the helper's Kernel/Add entry and rebooting rolls back this candidate independently of the hotkey bridge.
