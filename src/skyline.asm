; Scan the existing packed [ground,top] pairs. Each row has 31 pairs.
; Six groups cover offsets -14..-11,-10..-6,-5..0,0..5,6..10,11..14.
assume adl=1
section .text
extern _boxes, _boundCenter
public _scan_caps
_scan_caps:
    push ix
    ld ix,_boxes
    ld hl,(_boundCenter)
    ld de,-14*62-28+1
    add hl,de
    macro highest
        local keep
        cp a,(hl)
        jr nc,keep
        ld a,(hl)
    keep:
        inc hl
        inc hl
    end macro
    macro group idx,count
        ld a,(ix+idx)
        repeat count
            highest
        end repeat
        ld (ix+idx),a
    end macro
    macro slab count
        ld b,count
        call .scan
    end macro
    slab 4
    slab 5
    slab 6
    ld de,-62
    add hl,de
    slab 6
    slab 5
    slab 4
    pop ix
    ret
.scan:
    xor a,a
    ld (ix),a
    ld (ix+1),a
    ld (ix+2),a
    ld (ix+3),a
    ld (ix+4),a
    ld (ix+5),a
.row:
    group 0,4
    group 1,5
    group 2,6
    dec hl
    dec hl
    group 3,6
    group 4,5
    group 5,4
    ld de,4
    add hl,de
    dec b
    jp nz,.row
    lea ix,ix+6
    ret
