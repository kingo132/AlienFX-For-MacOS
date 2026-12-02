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
