	.include "asm/macros.inc"
	.include "global.inc"

.public _02178CD8
.public Boss7__rematchSawHealth
.public Boss7__catchNextActions
.public _02178DC8
.public _02178DCA
.public Boss7__hitboxes
.public _021796C2
.public _021796C4
.public _021796C6
.public _021796C8
.public _021796CA
.public _021796CC
.public _021796CE
.public _021796D0
.public _021796D2
.public _021796D4
.public _021796D6
.public Boss7__playerRanges
.public _021796DC
.public _021796E0
.public _021796E2
.public _021796E4
.public _021796E6
.public _021796E8
.public _021796EA
.public _021796EC
.public _021796EE
.public _021796F0
.public _021796F2
.public _021796F4
.public _021796F6
.public _021796F8
.public _021796FA
.public _021796FC
.public _021796FE
.public _02179700
.public _02179702
.public _02179704
.public _02179706
.public _02179708
.public _0217970A
.public _0217970C
.public _0217970E
.public _02179710
.public _02179712
.public _02179714
.public _02179716
.public _02179718
.public _0217971A
.public _0217971C
.public _0217971E
.public _02179720
.public _02179722
.public _02179724
.public _02179726
.public _02179728
.public _0217972A
.public _0217972C
.public _0217972E
.public _02179730
.public _02179732
.public _02179734
.public _02179736
.public _02179738
.public _0217973A
.public _0217973C
.public _0217973E
.public _02179740
.public _02179742
.public _02179744
.public _02179746
	


	.rodata

_02178CD8: // 0x02178CD8
    .word 2, 0x91A83, 0
    .word 2, 0x76539, 0x32000, 2, 0x91A83, 0
    .word 2, 0x76539, 0x32000, 2, 0x91A83, 0
    .word 2, 0x3FAA5, 0xC8000, 2, 0x5AFEF, 0
    .word 2, 0x3FAA5, 0x32000, 2, 0x5AFEF, 0
    .word 2, 0x3FAA5, 0x32000, 2, 0x5AFEF, 0
    .word 2, 0xACFCD, 0xC8000, 2, 0xC8517, 0
    .word 2, 0xACFCD, 0x32000, 2, 0xC8517, 0
    .word 2, 0xACFCD, 0x32000, 2, 0xC8517, 0
    .word 0xFFFF, 0, 0

Boss7__rematchSawHealth: // 0x02178DB0
    .word 0x2330366
	
Boss7__catchNextActions: // 0x02178DC6
    .hword 0x29

_02178DC8: // 0x02178DC8
    .hword 0x2A

_02178DCA: // 0x02178DCA
    .hword 0x25

	.data

Boss7__hitboxes: // 0x021796C0
    .hword 0xFFE2
	
_021796C2: // 0x021796C2
    .hword 0xFFE2

_021796C4: // 0x021796C4
    .hword 0x1E

_021796C6: // 0x021796C6
    .hword 0x1E

_021796C8: // 0x021796C8
    .hword 0xFFF0
	
_021796CA: // 0x021796CA
    .hword 0xFFC0
	
_021796CC: // 0x021796CC
    .hword 0x10
	
_021796CE: // 0x021796CE
    .hword 0
	
_021796D0: // 0x021796D0
    .hword 0xFFF0

_021796D2: // 0x021796D2
    .hword 0xFFF0

_021796D4: // 0x021796D4
    .hword 0x10
	
_021796D6: // 0x021796D6
    .hword 0x10

Boss7__playerRanges: // 0x021796D8
    .word 0
	
_021796DC: // 0x021796DC
    .word 0x80000
	
_021796E0: // 0x021796E0
	.hword 0

_021796E2: // 0x021796E2
	.hword 0x10
	
_021796E4: // 0x021796E4
	.hword 0

_021796E6: // 0x021796E6
	.hword 0x18

_021796E8: // 0x021796E8
    .hword 0xFFF6

_021796EA: // 0x021796EA
    .hword 0xFFF6

_021796EC: // 0x021796EC
    .hword 0xA

_021796EE: // 0x021796EE
    .hword 0xA

_021796F0: // 0x021796F0
    .hword 0xFFF6

_021796F2: // 0x021796F2
    .hword 0xFFF6

_021796F4: // 0x021796F4
    .hword 0xA

_021796F6: // 0x021796F6
    .hword 0xA

_021796F8: // 0x021796F8
    .hword 0xFFF6

_021796FA: // 0x021796FA
    .hword 0xFFF6

_021796FC: // 0x021796FC
    .hword 0xA

_021796FE: // 0x021796FE
    .hword 0xA

_02179700: // 0x02179700
    .hword 0xFFEC

_02179702: // 0x02179702
    .hword 0xFFF6

_02179704: // 0x02179704
    .hword 0x14

_02179706: // 0x02179706
    .hword 0xA

_02179708: // 0x02179708
    .hword 0xFFEC
	
_0217970A: // 0x0217970A
    .hword 0xFFF6
	
_0217970C: // 0x0217970C
    .hword 0x14
	
_0217970E: // 0x0217970E
    .hword 0xA
	
_02179710: // 0x02179710
    .hword 0xFFEC
	
_02179712: // 0x02179712
    .hword 0xFFF6
	
_02179714: // 0x02179714
    .hword 0x14
	
_02179716: // 0x02179716
    .hword 0xA

_02179718: // 0x02179718
    .hword 0xFFF6

_0217971A: // 0x0217971A
    .hword 0xFFF6

_0217971C: // 0x0217971C
    .hword 0xA

_0217971E: // 0x0217971E
    .hword 5

_02179720: // 0x02179720
    .hword 0xFFF6

_02179722: // 0x02179722
    .hword 0xFFF6

_02179724: // 0x02179724
    .hword 0xA

_02179726: // 0x02179726
    .hword 5

_02179728: // 0x02179728
	.hword 0xFFF6

_0217972A: // 0x0217972A
	.hword 0xFFF6

_0217972C: // 0x0217972C
	.hword 0xA

_0217972E: // 0x0217972E
	.hword 0x5

_02179730: // 0x02179730
    .hword 0xFFF4
	
_02179732: // 0x02179732
    .hword 0xFFFB

_02179734: // 0x02179734
    .hword 0xC

_02179736: // 0x02179736
    .hword 0xA

_02179738: // 0x02179738
    .hword 0xFFF4

_0217973A: // 0x0217973A
    .hword 0xFFFB

_0217973C: // 0x0217973C
    .hword 0xC

_0217973E: // 0x0217973E
    .hword 0xA

_02179740: // 0x02179740
	.hword 0xFFF4

_02179742: // 0x02179742
	.hword 0xFFFB

_02179744: // 0x02179744
	.hword 0xC

_02179746: // 0x02179746
	.hword 0xA
	