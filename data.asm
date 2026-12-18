.INCLUDE "hdr.asm"

.SECTION ".rodata_pal_title" SUPERFREE
master_pal:
    .INCBIN "master.pal"
master_pal_end:

flash_pal:
    .INCBIN "flash.pal"
flash_pal_end:

title_bg_pic:
    .INCBIN "title_bg.pic"
title_bg_pic_end:

title_bg_map:
    .INCBIN "title_bg.map"
title_bg_map_end:
.ENDS

.SECTION ".rodata_stage1_fg" SUPERFREE
forgotten_pass_pic:
    .INCBIN "forgotten_pass.pic"
forgotten_pass_pic_end:

forgotten_pass_map:
    .INCBIN "forgotten_pass.map"
forgotten_pass_map_end:
.ENDS

.SECTION ".rodata_stage1_bg" SUPERFREE
forgotten_sky_pic:
    .INCBIN "forgotten_sky.pic"
forgotten_sky_pic_end:

forgotten_sky_map:
    .INCBIN "forgotten_sky.map"
forgotten_sky_map_end:
.ENDS

.SECTION ".rodata_stage2_fg" SUPERFREE
ashen_pass_pic:
    .INCBIN "ashen_pass.pic"
ashen_pass_pic_end:

ashen_pass_map:
    .INCBIN "ashen_pass.map"
ashen_pass_map_end:
.ENDS

.SECTION ".rodata_stage2_bg" SUPERFREE
ashen_sky_pic:
    .INCBIN "ashen_sky.pic"
ashen_sky_pic_end:

ashen_sky_map:
    .INCBIN "ashen_sky.map"
ashen_sky_map_end:
.ENDS

.SECTION ".rodata_sprites" SUPERFREE
player_pic:
    .INCBIN "player.pic"
player_pic_end:

enemies_pic:
    .INCBIN "enemies.pic"
enemies_pic_end:

enemies2_pic:
    .INCBIN "enemies2.pic"
enemies2_pic_end:
.ENDS

.SECTION ".rodata_sfx" SUPERFREE
sfx_sword_brr:
    .INCBIN "sfx_sword.brr"
sfx_sword_brr_end:

sfx_hit_brr:
    .INCBIN "sfx_hit.brr"
sfx_hit_brr_end:
.ENDS