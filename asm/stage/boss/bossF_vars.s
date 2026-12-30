	.include "asm/macros.inc"
	.include "global.inc"

.public BossF__sHeadDamage
.public BossF__sCannonDamage
.public BossF__sBodyDamage
.public BossF__sArmDamage
.public BossF__sFollowUpActions
.public BossF__sFirstActions
.public BossF__sPhaseHealthMission
.public BossF__sPhaseHealth
.public BossF__sBombLineVelocity
.public _02179024
.public _02179028
.public _02179030
.public _0217903C
.public _02179040
.public _02179048
.public _02179050
.public _02179054
.public _02179058
.public _02179060
.public _02179064
.public _0217906C
.public _02179070
.public BossF__sVulcanForward
.public _0217907C
.public _02179084
.public _02179088
.public _02179090
.public _02179094
.public _0217909C
.public _021790A0
.public BossF__sHitDamageScale
.public BossF__sSparkDL
.public BossF__sActionsA
.public BossF__sActionsB
.public BossF__sCameraMove0
.public _02179128
.public BossF__sCameraMove1
.public _02179198
.public BossF__sCameraMove2
.public _02179204
.public BossF__sCameraMove3
.public _02179274
.public BossF__sMissileLeft
.public aWristL
.public _021792E8
.public aWristR_0
.public _021792F8
.public aBarrel_0
.public _02179308
.public aZ8DaiPl_0
.public aZ8TopPl_0
.public aZ8GunPl_0
.public aZ8WeekPl_0
.public aZ8HandPl_0
.public aZ8HeadPl_0
.public aZ8ArmBPl_0
.public aZ8ArmAPl_0
.public aZ8HDaiPl_0
.public aZ8SideAPl_0
.public aZ8ArmB2Pl_0
.public BossF__sBodyPaletteNames
.public BossF__sArmPaletteNames
.public BossF__sCannonPaletteNames
.public aBossfBodyNsbmd_0
.public aBossfBodyNsbca_0
.public aWeak_0
.public aHead_2
.public aArmL_0
.public aArmR_0
.public aCannonL_0
.public aCannonR_0
.public aBalkanL_0
.public aBalkanR_0
.public aBody_0
.public aExc_3
.public aBossfArmLNsbmd_0
.public aBossfArmLNsbca_0
.public aBossfArmRNsbmd_0
.public aBossfArmRNsbca_0
.public aBossfEtcNsbmd_0
.public aBsefHitBNsbmd_0
.public aBsef8ZJetNsbmd_0
.public aBsef8Float1Nsb_3
.public aBsef8WaveNsbmd_0
.public aBsef8BariaNsbm_0
.public aBsef8BFlash1Ns_1
.public aBsef8BFlash2Ns_1
.public aBsef8BeamNsbmd_0
.public aBossfStageNsbm_0
.public aBsefBombBac_1
.public aBsef8WaveNsbca_0
.public aBsef8Float1Nsb_4
.public aBsef8Float1Nsb_5
.public aBsef8Float1Nsb_6
.public aBsef8TargetBac_0
.public aBsef8InNsbmd_0
.public aBsef8InNsbca_0
.public aBsef8InNsbma_0
.public aAcFixKeyBac_0
.public aBsef8BFlash1Ns_2
.public aBsef8BeamNsbca_0
.public aBsef8BeamNsbta_0
.public aBsef8BeamNsbma_0
.public aBsef8BFlash2Ns_2
.public aBsef8WhiteBac_0
.public aBsef8BDmgNsbmd_0
	
	.bss

.public BossFStage__Singleton
BossFStage__Singleton: // 0x02179BA0
	.space 0x04 // Task*



	.rodata

BossF__sHeadDamage: // 0x02178FE8
    .word 0x670081
	
BossF__sCannonDamage: // 0x02178FEC
    .word 0x1560201
	
BossF__sBodyDamage: // 0x02178FF0
    .word 0x210034
	
BossF__sArmDamage: // 0x02178FF4
    .word 0x1560201
	
BossF__sFollowUpActions: // 0x02178FF8
    .word 0x60004, 0x50005
	
BossF__sFirstActions: // 0x02179000
    .word 0x10001, 0x40001
	
BossF__sPhaseHealthMission: // 0x02179008
    .word 0x4660466, 0x2CC03CC
	
BossF__sPhaseHealth: // 0x02179010
    .word 0x23303CC, 0xFF9C0100

BossF__sBombLineVelocity: // 0x02179018
    .word 0x3000, 0xFFFFF000, 0x3000
	
_02179024: // 0x02179024
    .word 0
	
_02179028: // 0x02179028
    .word 0x1000, 0

_02179030: // 0x02179030
    .word 0x12000, 0xFFFF0000, 0
	
_0217903C: // 0x0217903C
    .word 0

_02179040: // 0x02179040
    .word 0x1000, 0

_02179048: // 0x02179048
    .word 0, 0

_02179050: // 0x02179050
    .word 0x10000

_02179054: // 0x02179054
    .word 0

_02179058: // 0x02179058
    .word 0xFFFFE000, 0

_02179060: // 0x02179060
    .word 0

_02179064: // 0x02179064
    .word 0x1000, 0

_0217906C: // 0x0217906C
    .word 0

_02179070: // 0x02179070
    .word 0x1000, 0

BossF__sVulcanForward: // 0x02179078
    .word 0, 0

_0217907C: // 0x0217907C
    .word 0x10000

_02179084: // 0x02179084
    .word 0, 0

_02179088: // 0x02179088
    .word 0x10000

_02179090: // 0x02179090
    .word 0
	
_02179094: // 0x02179094
    .word 0x1000, 0

_0217909C: // 0x0217909C
    .word 0

_021790A0: // 0x021790A0
    .word 0x1000, 0

BossF__sHitDamageScale: // 0x021790A8
    .word 0x1000, 0x333, 0x266, 0x266, 0x266, 0x199
	
BossF__sSparkDL: // 0x021790C0
    .byte 0x40, 0x24, 0x24, 0x24, 0, 0, 0, 0, 0, 0, 0, 0, 0x40, 0, 1, 4, 0, 0, 0, 0, 0x41, 0, 0, 0

BossF__sActionsA: // 0x021790D8
    .word 0x10001, 0x10001, 0x10001, 0x40004, 0x40004, 0x50005, 0x50005, 0x60006

BossF__sActionsB: // 0x021790F8
    .word 0x30003, 0x30003, 0x30003, 0x20003, 0x20002, 0x20002, 0x60002, 0x60006

BossF__sCameraMove0: // 0x02179118
    .word 0, 0, 0, 0

_02179128: // 0x02179128
    .word 0xFFFFFC80, 0
    .word 8, 0
    .word 0xFFFFE400, 0, 0, 0, 0
    .word 0x64, 0
    .word 0xFFFFE400, 0, 0
    .word 0x380, 0
    .word 8, 0, 0, 0, 0, 0, 0, 0

BossF__sCameraMove1: // 0x02179188
    .word 0, 0, 0, 0

_02179198: // 0x02179198
    .word 0xFFFFFD40, 0xFFFFFF80, 8, 0
    .word 0xFFFFEA00, 0xFFFFFC00, 0, 0, 0
    .word 0x64, 0
    .word 0xFFFFEA00, 0xFFFFFC00, 0
    .word 0x2C0, 0x80, 8, 0, 0, 0, 0, 0, 0, 0

BossF__sCameraMove2: // 0x021791F8
    .word 0, 0, 0

_02179204: // 0x02179204
    .word 0x600, 0xFFFFFEC0, 0
    .word 8, 0x3000, 0xFFFFF600, 0, 0, 0, 0
    .word 0x96, 0x3000, 0xFFFFF600, 0
    .word 0xFFFFFA00, 0x140, 0
    .word 8, 0, 0, 0, 0, 0, 0, 0

BossF__sCameraMove3: // 0x02179268
    .word 0, 0, 0

_02179274: // 0x02179274
    .word 0x780, 0xFFFFFE40, 0xFFFFFC00, 8, 0x3C00, 0xFFFFF200
    .word 0xFFFFE000, 0, 0, 0
    .word 0x96, 0x3C00, 0xFFFFF200, 0xFFFFE000, 0xFFFFF880, 0x1C0
    .word 0x400, 8, 0, 0, 0, 0, 0, 0, 0

BossF__sMissileLeft: // 0x021792D8
    .word 0x8201000, 0x20180010
	
aWristL: // 0x021792E0
    .asciz "wrist_l"
    .align 4

_021792E8: // 0x021792E8
    .word 0, 0

aWristR_0: // 0x021792F0
    .asciz "wrist_r"
    .align 4

_021792F8: // 0x021792F8
    .word 0, 0

aBarrel_0: // 0x02179300
    .asciz "barrel"
    .align 4

_02179308: // 0x02179308
	.word 0, 0

	.data
aZ8DaiPl_0: // 0x02179798
    .asciz "z8_dai_pl"
    .align 4

aZ8TopPl_0: // 0x021797A4
    .asciz "z8_top_pl"
    .align 4

aZ8GunPl_0: // 0x021797B0
    .asciz "z8_gun_pl"
    .align 4

aZ8WeekPl_0: // 0x021797BC
    .asciz "z8_week_pl"
    .align 4

aZ8HandPl_0: // 0x021797C8
    .asciz "z8_hand_pl"
    .align 4

aZ8HeadPl_0: // 0x021797D4
    .asciz "z8_head_pl"
    .align 4

aZ8ArmBPl_0: // 0x021797E0
    .asciz "z8_arm_b_pl"
    .align 4

aZ8ArmAPl_0: // 0x021797EC
    .asciz "z8_arm_a_pl"
    .align 4

aZ8HDaiPl_0: // 0x021797F8
    .asciz "z8_h_dai_pl"
    .align 4

aZ8SideAPl_0: // 0x02179804
    .asciz "z8_side_a_pl"
    .align 4

aZ8ArmB2Pl_0: // 0x02179814
    .asciz "z8_arm_b2_pl"
    .align 4

BossF__sBodyPaletteNames: // 0x02179824
    .word aZ8ArmAPl_0         // "z8_arm_a_pl"
	.word aZ8DaiPl_0          // "z8_dai_pl"
	.word aZ8GunPl_0          // "z8_gun_pl"
	.word aZ8HDaiPl_0         // "z8_h_dai_pl"
	.word aZ8HeadPl_0         // "z8_head_pl"
	.word aZ8SideAPl_0        // "z8_side_a_pl"
	.word aZ8TopPl_0          // "z8_top_pl"
	.word aZ8WeekPl_0         // "z8_week_pl"

BossF__sArmPaletteNames: // 0x02179844
    .word aZ8ArmBPl_0, aZ8ArmB2Pl_0, aZ8HandPl_0, 0, 0, 0, 0, 0

BossF__sCannonPaletteNames: // 0x02179864
    .word aZ8GunPl_0, aZ8HDaiPl_0, 0, 0, 0, 0, 0, 0

aBossfBodyNsbmd_0: // 0x02179884
    .asciz "bossF_body.nsbmd"
    .align 4

aBossfBodyNsbca_0: // 0x02179898
    .asciz "bossF_body.nsbca"
    .align 4

aWeak_0: // 0x021798AC
    .asciz "weak"
    .align 4

aHead_2: // 0x021798B4
    .asciz "head"
    .align 4

aArmL_0: // 0x021798BC
    .asciz "arm_l"
    .align 4

aArmR_0: // 0x021798C4
    .asciz "arm_r"
    .align 4
	
aCannonL_0: // 0x021798CC
    .asciz "cannon_l"
    .align 4
	
aCannonR_0: // 0x021798D8
    .asciz "cannon_r"
    .align 4
	
aBalkanL_0: // 0x021798E4
    .asciz "balkan_l"
    .align 4
	
aBalkanR_0: // 0x021798F0
    .asciz "balkan_r"
    .align 4
	
aBody_0: // 0x021798FC
    .asciz "body"
    .align 4
	
aExc_3: // 0x02179904
    .asciz "exc"
    .align 4
	
aBossfArmLNsbmd_0: // 0x02179908
    .asciz "bossF_arm_l.nsbmd"
    .align 4
	
aBossfArmLNsbca_0: // 0x0217991C
    .asciz "bossF_arm_l.nsbca"
    .align 4
	
aBossfArmRNsbmd_0: // 0x02179930
    .asciz "bossF_arm_r.nsbmd"
    .align 4
	
aBossfArmRNsbca_0: // 0x02179944
    .asciz "bossF_arm_r.nsbca"
    .align 4
	
aBossfEtcNsbmd_0: // 0x02179958
    .asciz "bossF_etc.nsbmd"
    .align 4
	
aBsefHitBNsbmd_0: // 0x02179968
    .asciz "bsef_hit_b.nsbmd"
    .align 4
	
aBsef8ZJetNsbmd_0: // 0x0217997C
    .asciz "bsef8_z_jet.nsbmd"
    .align 4
	
aBsef8Float1Nsb_3: // 0x02179990
    .asciz "bsef8_float1.nsbmd"
    .align 4
	
aBsef8WaveNsbmd_0: // 0x021799A4
    .asciz "bsef8_wave.nsbmd"
    .align 4
	
aBsef8BariaNsbm_0: // 0x021799B8
    .asciz "bsef8_baria.nsbmd"
    .align 4
	
aBsef8BFlash1Ns_1: // 0x021799CC
    .asciz "bsef8_b_flash1.nsbmd"
    .align 4
	
aBsef8BFlash2Ns_1: // 0x021799E4
    .asciz "bsef8_b_flash2.nsbmd"
    .align 4
	
aBsef8BeamNsbmd_0: // 0x021799FC
    .asciz "bsef8_beam.nsbmd"
    .align 4
	
aBossfStageNsbm_0: // 0x02179A10
    .asciz "bossF_stage.nsbmd"
    .align 4
	
aBsefBombBac_1: // 0x02179A24
    .asciz "bsef_bomb.bac"
    .align 4
	
aBsef8WaveNsbca_0: // 0x02179A34
    .asciz "bsef8_wave.nsbca"
    .align 4
	
aBsef8Float1Nsb_4: // 0x02179A48
    .asciz "bsef8_float1.nsbca"
    .align 4
	
aBsef8Float1Nsb_5: // 0x02179A5C
    .asciz "bsef8_float1.nsbva"
    .align 4
	
aBsef8Float1Nsb_6: // 0x02179A70
    .asciz "bsef8_float1.nsbma"
    .align 4
	
aBsef8TargetBac_0: // 0x02179A84
    .asciz "bsef8_target.bac"
    .align 4
	
aBsef8InNsbmd_0: // 0x02179A98
    .asciz "bsef8_in.nsbmd"
    .align 4
	
aBsef8InNsbca_0: // 0x02179AA8
    .asciz "bsef8_in.nsbca"
    .align 4
	
aBsef8InNsbma_0: // 0x02179AB8
    .asciz "bsef8_in.nsbma"
    .align 4
	
aAcFixKeyBac_0: // 0x02179AC8
    .asciz "ac_fix_key.bac"
    .align 4
	
aBsef8BFlash1Ns_2: // 0x02179AD8
    .asciz "bsef8_b_flash1.nsbca"
    .align 4
	
aBsef8BeamNsbca_0: // 0x02179AF0
    .asciz "bsef8_beam.nsbca"
    .align 4
	
aBsef8BeamNsbta_0: // 0x02179B04
    .asciz "bsef8_beam.nsbta"
    .align 4
	
aBsef8BeamNsbma_0: // 0x02179B18
    .asciz "bsef8_beam.nsbma"
    .align 4
	
aBsef8BFlash2Ns_2: // 0x02179B2C
    .asciz "bsef8_b_flash2.nsbca"
    .align 4
	
aBsef8WhiteBac_0: // 0x02179B44
    .asciz "bsef8_white.bac"
    .align 4

aBsef8BDmgNsbmd_0: // 0x02179B54
    .asciz "bsef8_b_dmg.nsbmd"
    .align 4