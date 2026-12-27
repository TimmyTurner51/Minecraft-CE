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

; Each region entry is [mask, ceiling, pointer24]. The mask covers Y -6..+2. The lowest two share one bit.
; Start at the top of a column. CP sets carry for every non-air byte.
public _scan_regions, _scan_small
extern _regions, _startCell
; When the three-block jump and narrow FOV bound both hold, only
; +/-5 columns can be reached. Unvisited entries stay opaque.
_scan_small:
    push ix
    ld hl,(_startCell)
    ld de,-5*744-5*24+2
    add hl,de
    ld ix,_regions+5*(3*16+3)
    ld a,11
    ld b,a
    ld (_scan_regions.length+1),a
    ld de,744-11*24
    ld (_scan_regions.stride+1),de
    ld a,25
    ld (_scan_regions.nextRow+2),a
    jr _scan_regions.x
_scan_regions:
    push ix
    ld hl,(_startCell)
    ld de,-7*744-7*24+2
    add hl,de
    ld ix,_regions+5*(1*16+1)
    ld a,15
    ld b,a
    ld (_scan_regions.length+1),a
    ld de,744-15*24
    ld (_scan_regions.stride+1),de
    ld a,5
    ld (_scan_regions.nextRow+2),a
.x:
.length:
    ld c,15
.z:
    ld d,0
    repeat 7
        xor a,a
        cp a,(hl)
        rl d
        dec hl
    end repeat
    ld a,(hl)
    dec hl
    or a,(hl)
    neg
    rl d
    ld (ix),d
    ld de,6
    add hl,de
    ld (ix+2),hl
    ld de,26
    add hl,de
    lea ix,ix+5
    dec c
    jr nz,.z
.stride:
    ld de,744-15*24
    add hl,de
.nextRow:
    lea ix,ix+5
    djnz .x
    ; OR toward both edges along Z, then along X. Include the center.
    ld ix,_regions+5*(1*16+8)
    ld b,15
.zprefix:
    macro accumulate step
        ld a,(ix)
        repeat 7
            or a,(ix+step*%)
            ld (ix+step*%),a
        end repeat
    end macro
    accumulate 5
    accumulate -5
    lea ix,ix+80
    djnz .zprefix
    ld hl,_regions+5*(8*16+1)
    ld b,15
.xprefix:
    push hl
    ld de,80
    ld a,(hl)
    repeat 7
        add hl,de
        or a,(hl)
        ld (hl),a
    end repeat
    pop hl
    push hl
    ld de,-80
    ld a,(hl)
    repeat 7
        add hl,de
        or a,(hl)
        ld (hl),a
    end repeat
    pop hl
    ld de,5
    add hl,de
    djnz .xprefix
    pop ix
    ret

; For a signed displacement k by time 16384, remaining crossings through
; depth 14 stay in [k,end(k)] or its mirror. See tests/check_bounds.py.
; Project the column tops along Z, then X. Transpose as we go, using
; every other byte of a temporary buffer as scratch so both passes use stride 2.
public _scan_tails
extern _scratch
_scan_tails:
    push ix
    ld ix,(_boundCenter)
    ld de,-14*62+1
    add ix,de
    ld hl,(_scratch)
    ld de,58
    ld bc,29
.passZ:
    push hl
    call .reduce
    pop hl
    inc hl
    inc hl
    lea ix,ix+62
    dec c
    jr nz,.passZ

    ld ix,(_scratch)
    lea ix,ix+28
    ld hl,_regions+17*5+1
    ld de,80
    ld c,15
.passX:
    push hl
    call .reduce
    pop hl
    ld de,5
    add hl,de
    ld de,80
    lea ix,ix+58
    dec c
    jr nz,.passX
    pop ix
    ret

.reduce:
    macro checkTop off
        local keepTop
        cp a,(ix+2*(off))
        jr nc,keepTop
        ld a,(ix+2*(off))
    keepTop:
    end macro
    macro interval lo,hi
        ld a,(ix+2*(lo))
        repeat hi-lo
            checkTop lo+%
        end repeat
        ld (hl),a
        add hl,de
    end macro
    interval -14,-7
    interval -14,-6
    interval -13,-5
    interval -11,-4
    interval -9,-3
    interval -6,-2
    interval -4,-1
    interval -2,2
    interval 1,4
    interval 2,6
    interval 3,9
    interval 4,11
    interval 5,13
    interval 6,14
    interval 7,14
    ret
