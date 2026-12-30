	.include "asm/macros.inc"
	.include "global.inc"

.public Boss6Stage__phaseHealthThreshold
.public _021787E4
.public _021787E8
.public _021787EC
.public Boss6Stage__damageTable
.public _021787F4
.public _021787F8
.public _021787FC
.public _02178800
.public _02178804
.public _0217880C
.public _02178814
.public _02178818
.public _02178820
.public Boss6Stage__attackIntervalBonusTable
.public _02178828
.public _0217882C
.public Boss6__missileColliderOffsets
.public _02178834
.public _02178838
.public _0217883C
.public _02178840
.public _02178844
.public Boss6Stage__cameraUpMain
.public _0217884C
.public _02178854
.public _02178858
.public Boss6Stage__hitAngleLimitTable
.public Boss6Stage__cameraUpSub
.public _02178870
.public _02178878
.public _0217887C
.public _02178884
.public _02178888
.public _02178890
.public _02178898
.public _0217889C
.public _021788A0
.public _021788A4
.public _021788A8
.public _021788B0
.public _021788B8
.public _021788C8
.public _021788D0
.public _021788D8
.public _021788E0
.public _021788E8
.public _021788EC
.public _021788F8
.public _02178904
.public _02178908
.public _0217890C
.public _02178918
.public _0217891C
.public _02178928
.public _02178930
.public _02178938
.public _02178940
.public _02178948
.public _02178950
.public Boss6Stage__attackDelayTable
.public _02178964
.public _02178966
.public _02178968
.public Boss6Stage__hitAngleSpreadTable
.public _0217896C
.public Boss6Stage__damageMultiplierTable
.public Boss6Stage__platformAttackTable
.public _021789AC
.public Boss6Stage__platformMoveTable
.public _021789BC
.public _021789CC
.public Boss6Stage__platformActionDelayTable
.public _021789DC
.public _021789F0
.public Boss6Stage__hitForceXTable
.public Boss6Stage__hitForceYTable
.public _02178A2C
.public _02178A3C
.public _02178A44
.public _02178A6C
.public _02178A74
.public _02178A7C
.public _02178A84
.public _02178A94
.public _02178AAC
.public _02178AB4
.public _02178ABC
.public _02178AC4
.public _02178ACC
.public _02178AEC
.public _02178AFC
.public _02178B04
.public _02178B0C
.public _02178B14
.public _02178B24
.public _02178B34
.public _02178B4C
.public Boss6Stage__attackPatterns
.public _02178BDC
.public _02178BFC
.public _02178C5C
.public _02178C6C
.public Boss6Stage__ringScript
.public Boss6Stage__linePaletteName
.public Boss6Stage__attackCountTable
.public _021794E4
.public Boss6Stage__platformRotateSpeedTable
.public _021794E8
.public _021794EA
.public Boss6Stage__attackSequences
.public Boss6Stage__scrollSpeedTable
.public _02179500
.public Boss6Stage__skyPaletteNames
.public _02179514
.public _02179524
.public _02179534
.public Boss6Stage__platformCooldownTable
.public _02179548
.public Boss6__spawnScriptsEasy
.public Boss6__spawnScripts
.public Boss6__paletteNames
.public aPDPl
.public aFacePl
.public aPDbPl
.public aTunoPl
.public aEyeAPl
.public aJetBPl_0
.public aZ6BAPl_0
.public aSideAPl_0
.public aSideBPl_0
.public aKaitenPl_0
.public aStomacPl_0
.public aZ6Sky1Pl_0
.public aZ6Sky2Pl_0
.public aZ6Sky3Pl_0
.public aKaitenBPl_0
.public aZ6CloudPl_0
.public aKaitenSidePl_0
.public Boss6Stage__emptyPath
.public Boss6Stage__archiveName
.public aZ6TaLinePl
.public aBoss6Nsbca
.public aBodyWeak_0
.public aBodyMuzzle_0

.public BossArena__explosionFXSpawnTime
	
	.bss

.public Boss6Stage__Singleton
Boss6Stage__Singleton: // 0x02179B9C
	.space 0x04 // Task*
	


	.rodata

Boss6Stage__phaseHealthThreshold: // 0x021787E0
    .word 0x19902CC
	
_021787E4: // 0x021787E4
    .word 0
	
_021787E8: // 0x021787E8
    .word 0x14000
	
_021787EC: // 0x021787EC
    .word 0xA000

Boss6Stage__damageTable: // 0x021787F0
    .word 0x330040
	
_021787F4: // 0x021787F4
    .word 4

_021787F8: // 0x021787F8
    .word 4

_021787FC: // 0x021787FC
    .word 0

_02178800: // 0x02178800
    .word 0

_02178804: // 0x02178804
    .word 1, 2
	
_0217880C: // 0x0217880C
    .word 0, 0

_02178814: // 0x02178814
    .word 0x1000

_02178818: // 0x02178818
    .word 0, 0
	
_02178820: // 0x02178820
    .word 0x1000

Boss6Stage__attackIntervalBonusTable: // 0x02178824
    .word 0
	
_02178828: // 0x02178828
    .word 0x10000

_0217882C: // 0x0217882C
    .word 0x20001

Boss6__missileColliderOffsets: // 0x02178830
    .word 0xFFFF8000

_02178834: // 0x02178834
    .word 0xFFFEC000

_02178838: // 0x02178838
    .word 0xFFFE0000

_0217883C: // 0x0217883C
    .word 3
	
_02178840: // 0x02178840
    .word 0

_02178844: // 0x02178844
    .word 3

Boss6Stage__cameraUpMain: // 0x02178848
    .word 0

_0217884C: // 0x0217884C
    .word 0x1000, 0

_02178854: // 0x02178854
    .word 0

_02178858: // 0x02178858
    .word 0x1000, 0

Boss6Stage__hitAngleLimitTable: // 0x02178860
    .word 0x2D800B6, 0x88805B0, 0xE380B60
	
Boss6Stage__cameraUpSub: // 0x0217886C
    .word 0

_02178870: // 0x02178870
    .word 0x1000, 0

_02178878: // 0x02178878
    .word 0

_0217887C: // 0x0217887C
    .word 0x1000, 0

_02178884: // 0x02178884
    .word 0

_02178888: // 0x02178888
    .word 0x1000, 0

_02178890: // 0x02178890
    .word 0, 0

_02178898: // 0x02178898
    .word 0x1000

_0217889C: // 0x0217889C
    .word 1

_021788A0: // 0x021788A0
    .word 0

_021788A4: // 0x021788A4
    .word 2

_021788A8: // 0x021788A8
    .word 2, 0

_021788B0: // 0x021788B0
    .word 1, 0

_021788B8: // 0x021788B8
    .word 2, 0, 0, 0

_021788C8: // 0x021788C8
    .word 2, 0

_021788D0: // 0x021788D0
    .word 1, 0

_021788D8: // 0x021788D8
    .word 0, 0
	
_021788E0: // 0x021788E0
    .word 1, 0

_021788E8: // 0x021788E8
    .word 0

_021788EC: // 0x021788EC
    .word 1, 0, 0

_021788F8: // 0x021788F8
    .word 0, 0, 0
	
_02178904: // 0x02178904
    .word 1

_02178908: // 0x02178908
    .word 0

_0217890C: // 0x0217890C
    .word 1, 0, 0

_02178918: // 0x02178918
    .word 0

_0217891C: // 0x0217891C
    .word 1, 0, 0

_02178928: // 0x02178928
    .word 0, 0

_02178930: // 0x02178930
    .word 1, 0

_02178938: // 0x02178938
    .word 0, 0

_02178940: // 0x02178940
    .word 1, 0

_02178948: // 0x02178948
    .word 2, 0
	
_02178950: // 0x02178950
    .word 1, 0
	
Boss6Stage__attackDelayTable: // 0x02178958
    .word 0x7001E, 0x14000A, 0xA0003
	
_02178964: // 0x02178964
    .hword 5
	
_02178966: // 0x02178966
    .hword 3
	
_02178968: // 0x02178968
    .hword 5
	
Boss6Stage__hitAngleSpreadTable: // 0x0217896A
    .hword 0

_0217896C: // 0x0217896C
    .word 0x16C03FF, 0x2D803FF, 0x71C03FF, 0xB6003FF, 0xE3803FF
    .word 0x3FF

Boss6Stage__damageMultiplierTable: // 0x02178984
    .word 0x1000, 0xE66, 0xCCC, 0x999, 0x800, 0x666
	                        
Boss6Stage__platformAttackTable: // 0x0217899C
    .word 0x3C, 0x3000, 0x2D, 0x3800
	
_021789AC: // 0x021789AC
    .word 0x1E, 0x4000
	
Boss6Stage__platformMoveTable: // 0x021789B4
    .hword 0x3C, 0x78, 0x3C, 0x3C
	
_021789BC: // 0x021789BC
    .word 0x8000, 0xB4003C, 0x2D005A, 0x8800

_021789CC: // 0x021789CC
    .word 0xF0003C, 0x1E0078, 0x9000
	
Boss6Stage__platformActionDelayTable: // 0x021789D8
    .word 0

_021789DC: // 0x021789DC
    .word 0x3840000, 0x1E000F, 0xF0258, 0x1E, 0

_021789F0: // 0x021789F0
    .word 0x70258, 0x12C001E, 0x1E0007

Boss6Stage__hitForceXTable: // 0x021789FC
    .word 0x2000
	 
Boss6Stage__hitForceYTable: // 0x02178A00
    .word 0x6000, 0x2800, 0x5999, 0x3000, 0x5333, 0x4000, 0x4CCC, 0x4800, 0x4666, 0x5000, 0x4000

_02178A2C: // 0x02178A2C
    .word 0xA, 1, 0x6ED39, 0

_02178A3C: // 0x02178A3C
    .word 4, 0

_02178A44: // 0x02178A44
    .word 0xC37CD, 0x12C000, 4, 1, 0x447EF, 0x12C000, 0xFFFF, 2, 0, 0

_02178A6C: // 0x02178A6C
    .word 0xA, 0

_02178A74: // 0x02178A74
    .word 0xC37CD, 0

_02178A7C: // 0x02178A7C
    .word 4, 0

_02178A84: // 0x02178A84
    .word 0x1A2A5, 0x12C000, 4, 0

_02178A94: // 0x02178A94
    .word 0x99283, 0x12C000, 0xFFFF, 2, 0, 0

_02178AAC: // 0x02178AAC
    .word 0xA, 0

_02178AB4: // 0x02178AB4
    .word 0x6ED39, 0

_02178ABC: // 0x02178ABC
    .word 2, 0

_02178AC4: // 0x02178AC4
    .word 0x99283, 0

_02178ACC: // 0x02178ACC
    .word 4, 1, 0x447EF, 0x96000, 2, 1, 0xC37CD, 0

_02178AEC: // 0x02178AEC
    .word 0xFFFF, 2, 0, 0

_02178AFC: // 0x02178AFC
    .word 0xA, 0

_02178B04: // 0x02178B04
    .word 0x447EF, 0

_02178B0C: // 0x02178B0C
    .word 4, 0

_02178B14: // 0x02178B14
    .word 0xC37CD, 0x96000, 4, 0

_02178B24: // 0x02178B24
    .word 0x6ED39, 0x12C000, 4, 0

_02178B34: // 0x02178B34
    .word 0x99283, 0x12C000, 0xFFFF, 2, 0, 0

_02178B4C: // 0x02178B4C
    .word 0xA, 1, 0x6ED39, 0
    .word 4, 1, 0xC37CD, 0x96000, 4, 0
    .word 0xEDD17, 0x12C000, 4, 1, 0x99283, 0x12C000, 0xFFFF
    .word 2, 0, 0

Boss6Stage__attackPatterns: // 0x02178B9C
    .word _021787E4, 1, _021787E4, 1, _021787FC
    .word 2, _021787FC, 2, _021787FC, 2, _02178804
    .word 2, _0217889C, 3, _0217883C, 3

_02178BDC: // 0x02178BDC
    .word _02178804, 2, _0217889C, 3, _0217883C
    .word 3, _021787F4, 2

_02178BFC: // 0x02178BFC
    .word 0xA, 1, 0x99283, 0, 4, 1, 0x6ED39, 0x1C2000, 4, 0
    .word 0x447EF, 0x1C2000, 4, 0, 0xC37CD, 0x12C000, 4, 1, 0x6ED39
    .word 0x12C000, 0xFFFF, 2, 0, 0

_02178C5C: // 0x02178C5C
    .word 0xA, 1, 0x447EF, 0

_02178C6C: // 0x02178C6CC
    .word 4, 1, 0x99283, 0x12C000, 4, 1, 0x6ED39, 0x96000, 4
    .word 1, 0xC37CD, 0x12C000, 4, 0
    .word 0x447EF, 0x1C2000, 4, 1, 0x99283, 0x12C000, 0xFFFF
    .word 2, 0, 0

Boss6Stage__ringScript: // 0x02178CCC
    .word 0xA, 0x76539, 0

	.data

Boss6Stage__linePaletteName: // 0x021794DC
    .word aZ6BAPl_0 // "z6_b_a_pl"

Boss6Stage__attackCountTable: // 0x021794E0
    .word 0x10001
	
_021794E4: // 0x021794E4
    .hword 2
	
Boss6Stage__platformRotateSpeedTable: // 0x021794E6
    .hword 0
	
_021794E8: // 0x021794E8
	.byte 0x3C, 0

_021794EA: // 0x021794EA
    .hword 0x5B
	
Boss6Stage__attackSequences: // 0x021794EC
    .word _02179524
	.word _02179534
	.word _02179514

Boss6Stage__scrollSpeedTable: // 0x021794F8
    .word 0x5000, 0x8000
	
_02179500: // 0x02179500
    .word 0xB000
	
Boss6Stage__skyPaletteNames: // 0x02179504
    .word aZ6CloudPl_0        // "z6_cloud_pl"
	.word aZ6Sky1Pl_0         // "z6_sky_1_pl"
	.word aZ6Sky2Pl_0         // "z6_sky_2_pl"
	.word aZ6Sky3Pl_0         // "z6_sky_3_pl"

_02179514: // 0x02179514
    .word _02178948
	.word _021788A8
	.word _021788B8
	.word _021788C8

_02179524: // 0x02179524
    .word _021788D8
	.word _021788D8
	.word _021788E8
	.word _021788F8

_02179534: // 0x02179534
    .word _02178908
	.word _02178918
	.word _02178928
	.word _02178938

Boss6Stage__platformCooldownTable: // 0x02179544
	.word 0

_02179548: // 0x02179548
    .word 0x4B00000, 0x1E000F, 0x70384, 0x1E

Boss6__spawnScriptsEasy: // 0x02179558
    .word _02178AAC
	.word _02178A2C
	.word _02178A6C
	.word _02178AFC
	.word _02178B4C
	.word _02178C5C
	.word _02178BFC

Boss6__spawnScripts: // 0x02179574
    .word _02178AAC
	.word _02178A2C
	.word _02178A6C
	.word _02178AFC
	.word _02178B4C
	.word _02178C5C
	.word _02178BFC

Boss6__paletteNames: // 0x02179590
    .word aFacePl             // "face_pl"
	.word aEyeAPl             // "eye_a_pl"
	.word aJetBPl_0           // "jet_b_pl"
	.word aKaitenPl_0         // "kaiten_pl"
	.word aKaitenBPl_0        // "kaiten_b_pl"
	.word aKaitenSidePl_0     // "kaiten_side_pl"
	.word aPDPl               // "p_d_pl"
	.word aPDbPl              // "p_db_pl"
	.word aSideAPl_0          // "side_a_pl"
	.word aSideBPl_0          // "side_b_pl"
	.word aStomacPl_0         // "stomac_pl"
	.word aTunoPl             // "tuno_pl"

aPDPl: // 0x021795C0
    .asciz "p_d_pl"
    .align 4

aFacePl: // 0x021795C8
    .asciz "face_pl"
    .align 4

aPDbPl: // 0x021795D0
    .asciz "p_db_pl"
    .align 4

aTunoPl: // 0x021795D8
    .asciz "tuno_pl"
    .align 4

aEyeAPl: // 0x021795E0
    .asciz "eye_a_pl"
    .align 4

aJetBPl_0: // 0x021795EC
    .asciz "jet_b_pl"
    .align 4

aZ6BAPl_0: // 0x021795F8
    .asciz "z6_b_a_pl"
    .align 4

aSideAPl_0: // 0x02179604
    .asciz "side_a_pl"
    .align 4

aSideBPl_0: // 0x02179610
    .asciz "side_b_pl"
    .align 4

aKaitenPl_0: // 0x0217961C
    .asciz "kaiten_pl"
    .align 4

aStomacPl_0: // 0x02179628
    .asciz "stomac_pl"
    .align 4

aZ6Sky1Pl_0: // 0x02179634
    .asciz "z6_sky_1_pl"
    .align 4

aZ6Sky2Pl_0: // 0x02179640
    .asciz "z6_sky_2_pl"
    .align 4

aZ6Sky3Pl_0: // 0x0217964C
    .asciz "z6_sky_3_pl"
    .align 4

aKaitenBPl_0: // 0x02179658
    .asciz "kaiten_b_pl"
    .align 4

aZ6CloudPl_0: // 0x02179664
    .asciz "z6_cloud_pl"
    .align 4

aKaitenSidePl_0: // 0x02179670
    .asciz "kaiten_side_pl"
    .align 4

Boss6Stage__emptyPath: // 0x02179680
    .word 0
	
Boss6Stage__archiveName: // 0x02179684
    .word 0x637865
	
aZ6TaLinePl: // 0x02179688
    .asciz "z6_ta_line_pl"
    .align 4

aBoss6Nsbca: // 0x02179698
    .asciz "/boss6.nsbca"
    .align 4

aBodyWeak_0: // 0x021796A8
    .asciz "body_weak"
    .align 4

aBodyMuzzle_0: // 0x021796B4
    .asciz "body_muzzle"
    .align 4