// Area-51m R2: forward EC/WMI hotkeys to VoodooPS2 without changing brightness keys.
// Verified against the running machine's 296525-byte ALWARE/ALIENWRE DSDT.
// Requires the scoped _Q0F -> XQ0F rename and e070...e077 ADB mappings.
DefinitionBlock ("", "SSDT", 2, "AFXMAC", "AFXKEY", 0x00010000)
{
    External (\_SB.PCI0.LPCB.EC0, DeviceObj)
    External (\_SB.PCI0.LPCB.EC0.XQ0F, MethodObj)
    External (\_SB.PCI0.LPCB.EC0.OSDW, FieldUnitObj)
    External (\_SB.PCI0.LPCB.EC0.UTPC, FieldUnitObj)
    External (\_SB.PCI0.LPCB.EC0.UBME, FieldUnitObj)
    External (\_SB.PCI0.LPCB.EC0.UIED, FieldUnitObj)
    External (\_SB.PCI0.LPCB.EC0.UD6K, FieldUnitObj)
    External (\_SB.PCI0.LPCB.EC0.USLM, FieldUnitObj)
    External (\_SB.PCI0.PS2K, DeviceObj)

    Scope (\_SB.PCI0.LPCB.EC0)
    {
        Method (_Q0F, 0, Serialized)
        {
            // Snapshot before firmware consumes/clears the event flags.
            Local0 = ToInteger (OSDW)
            Local1 = UTPC
            Local2 = UBME
            Local3 = (UIED | UD6K | USLM)
            XQ0F ()
            If (_OSI ("Darwin"))
            {
                // 0x04xx asks VoodooPS2 for one extended make+break pair.
                // Neutral channels (excluding brightness keys F14/F15) retain otherwise unhandled events
                // for physical-key identification after the first reboot.
                Switch (ToInteger (Local0))
                {
                    Case (One) { Notify (\_SB.PCI0.PS2K, 0x0470) } // F16, unidentified channel
                    Case (0x02) { Notify (\_SB.PCI0.PS2K, 0x0471) } // F17, unidentified channel
                    Case (0x03)
                    {
                        If (Local1) { Notify (\_SB.PCI0.PS2K, 0x0477) } // F20, touchpad
                        If (Local2) { Notify (\_SB.PCI0.PS2K, 0x0472) } // F13, battery flag
                        If (Local3) { Notify (\_SB.PCI0.PS2K, 0x0476) } // F19, application flags
                    }
                    Case (0x04) { Notify (\_SB.PCI0.PS2K, 0x0475) } // F18, radio event
                    Case (0x05) { Notify (\_SB.PCI0.PS2K, 0x0473) } // F13, unidentified channel
                    Case (0x06) { Notify (\_SB.PCI0.PS2K, 0x0474) } // F16, unidentified channel
                }
            }
        }
    }
}
