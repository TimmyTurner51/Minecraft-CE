; Rasterize one convex face. Corner order is TL, TR, BR, BL in
; texture space. Each row holds two [x,u,v] triples in the terrain
; reconstruction buffer which is free once the last ray has finished.
assume adl=1
section .text
public _quad
extern _rasterWork,_pigMap,_pigOut,_pigDistance,_pigRowStep,_menuEdges,_opaqueBar
_quad:
    push ix
    exx
    push hl
    push de
    push bc
    exx
    ld ix,9
    add ix,sp
    ex af,af'
    push af
    ex af,af'
    ; Skip covered spans before doing any texture interpolation.
    ld a,(_menuEdges)
    or a,a
    jr z,.game
    ld a,18
    ld b,4
    ld c,152
    jr .cover
.game:
    ld a,(_opaqueBar)
    or a,a
    ld a,120
    jr z,.cover
    ld a,104
    ld b,44
    ld c,72
.cover:
    ld (.cut+1),a
    ld a,b
    ld (.skipX+1),a
    ld a,c
    ld (.skipW+1),a
    ld a,120
    ld (.lo+1),a
    xor a,a
    ld (.hi+1),a
    macro edge i,j,kind
        ld hl,(ix+i)
        ld de,(ix+j)
        ld a,kind
        call .edge
    end macro
    edge 6,9,0
    edge 9,12,1
    edge 12,15,2
    edge 15,6,3
    ld hl,(ix+18)
    ld (.tile+1),hl
    ld a,(_pigDistance)
    ld (.limit+1),a
.lo:
    ld a,120
    ld b,a
.hi:
    ld a,0
    sub a,b
    jp c,.end
    jp z,.end
    ld (.rows+1),a
    ld a,b
    ld (.y+1),a
    ld bc,0
    ld b,160
    ld c,a
    mlt bc
    ld hl,0
    add hl,bc
    add hl,hl
    add hl,hl
    ld de,(_pigOut)
    add hl,de
    ld (.row+1),hl
    ld hl,_rasterWork
    ld b,6
    ld c,a
    mlt bc
    add hl,bc
    push hl
    pop iy
    ; Interpolate one UV component across this span. BC holds
    ; 256/width in C. Sample halfway across the first pixel.
    macro span start,finish,dest,step
        local pos,done,half,finishUV
        ld a,(iy+finish)
        sub a,(iy+start)
        jr nc,pos
        neg
        ld b,a
        mlt bc
        ld a,b
        neg
        jr done
    pos:
        ld b,a
        mlt bc
        ld a,b
    done:
        ld (step+1),a
        ; The slope may exceed 127 on a one-pixel span. Average
        ; first and last coordinates explicitly for that case.
        ld a,(iy+start)
        ld dest,a
        ld a,l
        cp a,255
        jr nz,half
        ld a,(iy+finish)
        add a,dest
        rra
        ld dest,a
        jr finishUV
    half:
        ld a,(step+1)
        sra a
        add a,dest
        ld dest,a
    finishUV:
        ld c,l
    end macro
.scan:
    ld a,(.y+1)
.cut:
    cp a,120
    jr c,.whole
    ld a,(.skipX+1)
    ld c,a
    ld a,(.skipW+1)
    ld b,a
    ld a,(iy)
    sub a,c
    cp a,b
    jr nc,.partial
    ld a,(iy+3)
    sub a,c
    cp a,b
    jp c,.next
.partial:
    xor a,a
    jr .select
.whole:
    ld a,.visible-.clip
.select:
    ld (.panel+1),a
    ld a,(iy)
    ld c,(iy+3)
    cp a,c
    jp z,.next
    jr nc,.reverse
    ld b,c
    ld c,a
    ld a,b
    sub a,c
    ld b,a
    push bc
    call .recip
    span 1,4,d,.du
    span 2,5,e,.dv
    jp .setup
.reverse:
    sub a,c
    ld b,a
    push bc
    call .recip
    span 4,1,d,.du
    span 5,2,e,.dv
.setup:
    ld bc,0
    exx
.y:
    ld a,0
    srl a
    srl a
    ld bc,0
    ld b,40
    ld c,a
    mlt bc
    ld hl,(_pigMap)
    add hl,bc
    pop bc
    ld a,c
    srl a
    srl a
    ld de,0
    ld e,a
    add hl,de
    push hl
    pop ix
.row:
    ld hl,0
    ld e,c
    add hl,de
    add hl,de
    ld de,(_pigRowStep)
.pixel:
.panel:
    jr .visible
.clip:
    ld a,c
.skipX:
    sub a,4
.skipW:
    cp a,152
    jr c,.skip
.visible:
    ld a,(ix)
.limit:
    cp a,0
    jr c,.skip
    exx
    ld a,e
    rrca
    rrca
    and a,56
    ld c,a
    ld a,d
    rlca
    rlca
    rlca
    and a,7
    or a,c
    ld c,a
.tile:
    ld hl,0
    add hl,bc
    ld a,(hl)
    exx
    ld (hl),a
    inc hl
    ld (hl),a
    add hl,de
    ld (hl),a
    inc hl
    ld (hl),a
    or a,a
    sbc hl,de
    jr .advance
.skip:
    inc hl
    inc hl
.advance:
    exx
    ld a,d
.du:
    add a,0
    ld d,a
    ld a,e
.dv:
    add a,0
    ld e,a
    exx
    inc c
    ld a,c
    and a,3
    jr nz,.same
    inc ix
.same:
    djnz .pixel
    exx
.next:
    lea iy,iy+6
    ld hl,(.row+1)
    ld de,640
    add hl,de
    ld (.row+1),hl
    ld hl,.y+1
    inc (hl)
.rows:
    ld a,0
    dec a
    ld (.rows+1),a
    jp nz,.scan
.end:
    ex af,af'
    pop af
    ex af,af'
    exx
    pop bc
    pop de
    pop hl
    exx
    pop ix
    ret
.recip:
    ld a,b
    ld hl,spanRecip
    ld bc,0
    ld c,a
    add hl,bc
    ld l,(hl)
    ld c,l
    ret

.edge:
    push ix
    push hl
    pop ix
    push de
    pop iy
    ld b,a
    ld a,(ix+1)
    cp a,(iy+1)
    jp z,.flat
    ld hl,_rasterWork
    jr c,.down
    push ix
    push iy
    pop ix
    pop iy
    ld hl,_rasterWork+3
    set 2,b
.down:
    ld a,b
    ld (.kind+1),a
    ld a,(.lo+1)
    cp a,(ix+1)
    jr c,.min
    ld a,(ix+1)
    ld (.lo+1),a
.min:
    ld a,(.hi+1)
    cp a,(iy+1)
    jr nc,.max
    ld a,(iy+1)
    ld (.hi+1),a
.max:
    ld bc,0
    ld b,6
    ld c,(ix+1)
    mlt bc
    add hl,bc
    push hl
    ld a,(iy+1)
    sub a,(ix+1)
    ld bc,0
    ld c,a
    push bc
    ld hl,edgeRecip
    add hl,bc
    add hl,bc
    ld a,(iy)
    sub a,(ix)
    push af
    jr nc,.positive
    neg
.positive:
    ld de,0
    ld d,a
    ld e,(hl)
    mlt de
    inc hl
    ld b,a
    ld c,(hl)
    mlt bc
    ld hl,0
    ld l,d
    add hl,bc
    pop af
    jr nc,.slope
    ex de,hl
    ld hl,0
    or a,a
    sbc hl,de
.slope:
    ex de,hl
    pop bc
    pop iy
    ld hl,spanRecip
    add hl,bc
    ld b,c
    ld c,(hl)
    xor a,a
    ld (.stepU+1),a
    ld (.stepV+1),a
    ; The low two bits select a side. Bit two reverses its direction.
.kind:
    ld a,0
    ld h,a
.axis:
    ; L varies along the chosen axis. Calculate its starting value
    ; from direction, using the midpoint of the first sample.
    ld a,h
    and a,6
    cp a,2
    jr z,.neg
    cp a,4
    jr z,.neg
    ld a,c
    srl a
    ld l,a
    ld a,c
    jr .fixed
.neg:
    ld a,c
    srl a
    cpl
    ld l,a
    ld a,c
    neg
.fixed:
    bit 0,h
    jr nz,.vertical
    ld (.stepU+1),a
    ld c,0
    bit 1,h
    jr z,.ready
    dec c
    jr .ready
.vertical:
    ld (.stepV+1),a
    ld c,l
    ld l,255
    bit 1,h
    jr z,.ready
    ld l,0
.ready:
    ld a,l
    ld hl,128
    ld h,(ix)
.line:
    ld (iy),h
    ld (iy+1),a
    ld (iy+2),c
.stepU:
    add a,0
    ex af,af'
    ld a,c
.stepV:
    add a,0
    ld c,a
    ex af,af'
    lea iy,iy+6
    add hl,de
    djnz .line
.flat:
    pop ix
    ret
spanRecip:
    db 255,255,128,85,64,51,42,36,32,28,25,23,21,19,18,17
    db 16,15,14,13,12,12,11,11,10,10,9,9,9,8,8,8
    db 8,7,7,7,7,6,6,6,6,6,6,5,5,5,5,5
    db 5,5,5,5,4,4,4,4,4,4,4,4,4,4,4,4
    db 4,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3
    db 3,3,3,3,3,3,2,2,2,2,2,2,2,2,2,2
    db 2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2
    db 2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2
    db 2,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1
    db 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1
    db 1
; Project eight camera-space corners. The visible half-viewport fits
; within seven magnitude bits. Division saturates off-screen vertices.
public _projectBox
_projectBox:
    push ix
    ld ix,0
    add ix,sp
    ld iy,(ix+9)
    ld a,(ix+12)
    ld (.factor+1),a
    ld ix,(ix+6)
    ld a,8
    ld (.count+1),a
.vertex:
    ld hl,(ix+6)
    ld de,84
    or a,a
    sbc hl,de
    jp m,.reject
    add hl,de
    repeat 7
        add hl,hl
    end repeat
    ld (.denom+1),hl
    macro coord disp,mid,offset
        local clamped,positive
        ld hl,(ix+disp)
        call .project
        cp a,mid
        jr c,clamped
        ld a,mid
    clamped:
        bit 7,(ix+disp+2)
        jr z,positive
        neg
    positive:
        add a,mid
        ld (iy+offset),a
    end macro
    coord 0,80,0
    coord 3,60,1
    lea ix,ix+9
    lea iy,iy+2
.count:
    ld a,0
    dec a
    ld (.count+1),a
    jp nz,.vertex
    ; Discard a complete part if its projected rectangle fits in
    ; the opaque menu. Parts crossing an edge still clip per sample.
    ld a,(_menuEdges)
    or a,a
    jr z,.accept
    ld b,8
.inside:
    ld a,(iy-1)
    cp a,18
    jr c,.accept
    ld a,(iy-2)
    sub a,4
    cp a,153
    jr nc,.accept
    lea iy,iy-2
    djnz .inside
    jr .reject
.accept:
    ld hl,1
    pop ix
    ret
.reject:
    ld hl,0
    pop ix
    ret
.project:
    ld de,0
    bit 7,h
    jr z,.abs
    ex de,hl
    ld hl,0
    or a,a
    sbc hl,de
.abs:
    ld de,0
    ld bc,0
.factor:
    ld c,0
    ld b,h
    ld d,l
    ld e,c
    mlt bc
    mlt de
    ld hl,0
    ld h,c
    add hl,de
    ; BC high product byte adds 65536. Here h is at most 20.
    ld a,b
    or a,a
    jr z,.low
    ld de,65536
.high:
    add hl,de
    dec a
    jr nz,.high
.low:
.denom:
    ld de,0
    or a,a
    sbc hl,de
    jr nc,.large
    add hl,de
    xor a,a
    macro quotient
        local keep
        add hl,hl
        or a,a
        sbc hl,de
        jr nc,keep
        add hl,de
    keep:
        rla
    end macro
    repeat 7
        quotient
    end repeat
    cpl
    and a,127
    ret
.large:
    ld a,127
    ret

edgeRecip:
    dw 65535,65535,32768,21845,16384,13107,10923,9362,8192,7282
    dw 6554,5958,5461,5041,4681,4369,4096,3855,3641,3449
    dw 3277,3121,2979,2849,2731,2621,2521,2427,2341,2260
    dw 2185,2114,2048,1986,1928,1872,1820,1771,1725,1680
    dw 1638,1598,1560,1524,1489,1456,1425,1394,1365,1337
    dw 1311,1285,1260,1237,1214,1192,1170,1150,1130,1111
    dw 1092,1074,1057,1040,1024,1008,993,978,964,950
    dw 936,923,910,898,886,874,862,851,840,830
    dw 819,809,799,790,780,771,762,753,745,736
    dw 728,720,712,705,697,690,683,676,669,662
    dw 655,649,643,636,630,624,618,612,607,601
    dw 596,590,585,580,575,570,565,560,555,551
    dw 546
