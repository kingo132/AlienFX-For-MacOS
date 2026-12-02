DefinitionBlock ("", "DSDT", 2, "AFXMAC", "AFXTEST", 1)
{
    Scope (\_SB) {
        Device (PCI0) {
            Name (_HID, "PNP0A08")
            Device (PS2K) { Name (_HID, "PNP0303") }
            Device (LPCB) {
                Name (_HID, "PNP0A05")
                Device (EC0) {
                    Name (_HID, "PNP0C09")
                    OperationRegion (TEST, SystemMemory, 0, 8)
                    Field (TEST, ByteAcc, NoLock, Preserve) {
                        OSDW, 8, UTPC, 8, UBME, 8, UIED, 8, UD6K, 8, USLM, 8
                    }
                    Name (CALL, Zero)
                    Method (XQ0F, 0) { CALL++; OSDW=Zero; UTPC=Zero; UBME=Zero; UIED=Zero; UD6K=Zero; USLM=Zero }
                }
            }
        }
    }
    External (\_SB.PCI0.LPCB.EC0._Q0F, MethodObj)
    Method (TST0, 1) { \_SB.PCI0.LPCB.EC0.OSDW=Arg0; \_SB.PCI0.LPCB.EC0.UTPC=One; \_SB.PCI0.LPCB.EC0._Q0F(); Return (\_SB.PCI0.LPCB.EC0.CALL) }
}
