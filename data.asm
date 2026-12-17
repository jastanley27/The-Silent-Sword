.include "hdr.asm"

.section ".rodata1" superfree

; ---- Background (Forgotten Pass) ----
forgotten_pass_pic:
.incbin "forgotten_pass.pic"
forgotten_pass_pic_end:

forgotten_pass_map:
.incbin "forgotten_pass.map"
forgotten_pass_map_end:

forgotten_pass_pal:
.incbin "forgotten_pass.pal"
forgotten_pass_pal_end:

; ---- Title background (optional) ----
title_bg_pic:
.incbin "title_bg.pic"
title_bg_pic_end:

title_bg_map:
.incbin "title_bg.map"
title_bg_map_end:

title_bg_pal:
.incbin "title_bg.pal"
title_bg_pal_end:

; ---- Player sprite ----
player_pic:
.incbin "player.pic"
player_pic_end:

player_pal:
.incbin "player.pal"
player_pal_end:

; ---- Enemies sprite sheet ----
enemies_pic:
.incbin "enemies.pic"
enemies_pic_end:

enemies_pal:
.incbin "enemies.pal"
enemies_pal_end:

.ends