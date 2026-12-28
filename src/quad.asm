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
    ; Carry a fractional byte down both edges and across each
    ; span. Truncating a 50-pixel step used to lose the last texel.
    macro span start,finish,step
        local pos,done
        ld a,(iy+finish)
        sub a,(iy+start)
        push af
        jr nc,pos
        neg
    pos:
        ld d,a
        ld e,c
        mlt de
        ld l,a
        ld h,b
        mlt hl
        ld e,d
        ld d,0
        add hl,de
        pop af
        jr nc,done
        ex de,hl
        ld hl,0
        or a,a
        sbc hl,de
        scf
    done:
        ld (step+1),hl
        rr h
        rr l
        ld a,h
        add a,(iy+start)
        ld h,a
    end macro
.scan:
    ld a,(.y+1)
.cut:
    cp a,120
    jr c,.whole
    ld a,(.skipX+1)
    add a,47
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
    jp nc,.reverse
    ld b,c
    ld c,a
    ld a,b
    sub a,c
    ld b,a
    push bc
    dec a
    jp z,.one
    call .recip
    span 1,4,.du
    push hl
    span 2,5,.dv
    ex de,hl
    pop hl
    jp .setup
.reverse:
    sub a,c
    ld b,a
    push bc
    dec a
    jr z,.one
    call .recip
    span 4,1,.du
    push hl
    span 5,2,.dv
    ex de,hl
    pop hl
    jr .setup
.one:
    ; A single sample sits at the midpoint. No UV step is consumed.
    ld a,(iy+1)
    add a,(iy+4)
    rra
    ld h,a
    ld a,(iy+2)
    add a,(iy+5)
    rra
    ld d,a
.setup:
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
    sub a,47
    jr nc,.onPage
    ; Advance both coordinates across the cropped left side.
.left:
    exx
    ld bc,(.du+1)
    add hl,bc
    ex de,hl
    ld bc,(.dv+1)
    add hl,bc
    ex de,hl
    exx
    dec b
    jp z,.discard
    inc a
    jr nz,.left
.onPage:
    ld c,a
    ld a,160
    sub a,c
    jp c,.discard
    jp z,.discard
    cp a,b
    jr nc,.right
    ld b,a
.right:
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
    ld a,d
    rrca
    rrca
    and a,56
    ld c,a
    ld a,h
    rlca
    rlca
    rlca
    and a,7
    or a,c
.tile:
    ld bc,0
    add a,c
    jr nc,.samePage
    ld c,255
    inc bc
.samePage:
    ld c,a
    ld a,(bc)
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
.du:
    ld bc,0
    add hl,bc
    ex de,hl
.dv:
    ld bc,0
    add hl,bc
    ex de,hl
    exx
    inc c
    ld a,c
    and a,3
    jr nz,.same
    inc ix
.same:
    djnz .pixel
.discard:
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
    ld hl,edgeRecip
    ld bc,0
    ld c,a
    add hl,bc
    add hl,bc
    ld c,(hl)
    inc hl
    ld b,(hl)
    ld de,0
    ld hl,0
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
    ld a,0
    rla
    ld (.sign+1),a
    or a,a
    jr z,.slope
    ex de,hl
    ld hl,0
    or a,a
    sbc hl,de
.slope:
    ex de,hl
    pop bc
    pop iy
    ld b,c
    ld a,c
    exx
    ld bc,0
    ld c,a
    ld hl,edgeRecip
    add hl,bc
    add hl,bc
    ld de,0
    ld e,(hl)
    inc hl
    ld d,(hl)
    ld hl,0
    ld h,d
    ld l,e
    srl h
    rr l
.kind:
    ld a,0
    ld b,a
    and a,6
    cp a,2
    jr z,.neg
    cp a,4
    jr nz,.axis
.neg:
    ld a,h
    cpl
    ld h,a
    ld a,l
    cpl
    ld l,a
    push hl
    ld hl,0
    or a,a
    sbc hl,de
    ex de,hl
    pop hl
.axis:
    ld a,b
    and a,1
    inc a
    ld (.vary+2),a
    xor a,3
    ld (.fixed+2),a
    ld a,b
    inc a
    and a,2
    jr z,.zero
    ld a,255
.zero:
    ld c,a
    exx
    ; Evaluate X at the vertical pixel centre too. Use the sign
    ; of the edge, since a one-row slope can exceed signed Q8.8.
    ld h,d
    ld l,e
.sign:
    ld a,0
    rra
    rr h
    rr l
    ld a,h
    add a,(ix)
    ld h,a
    ld a,l
    add a,128
    ld l,a
    jr nc,.rounded
    inc h
.rounded:
.line:
    ld (iy),h
    exx
.vary:
    ld (iy+1),h
.fixed:
    ld (iy+2),c
    add hl,de
    exx
    lea iy,iy+6
    add hl,de
    djnz .line
.flat:
    pop ix
    ret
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
    ld de,84*8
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
        bit 7,(ix+disp+2)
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
    ; Reserve 47 samples beyond each horizontal edge so that
    ; a turn clips the span without squeezing the texture.
    coord 0,127,0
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
    sub a,51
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
    ; The upper product is a 16-bit value. Shift it in registers
    ; rather than making a second stack frame per coordinate.
    ld hl,0
    ld h,b
    ld l,c
    repeat 8
        add hl,hl
    end repeat
    add hl,de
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
    ; Round the projected coordinate with the final remainder.
    cpl
    and a,127
    add hl,hl
    or a,a
    sbc hl,de
    ret c
    inc a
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
    dw 546,542,537,533,529,524,520,516,512,508
    dw 504,500,496,493,489,485,482,478,475,471
    dw 468,465,462,458,455,452,449,446,443,440
    dw 437,434,431,428,426,423,420,417,415,412
    dw 410,407,405,402,400,397,395,392,390,388
    dw 386,383,381,379,377,374,372,370,368,366
    dw 364,362,360,358,356,354,352,350,349,347
    dw 345,343,341,340,338,336,334,333,331,329
    dw 328,326,324,323,321,320,318,317,315,314
    dw 312,311,309,308,306,305,303,302,301,299
    dw 298,297,295,294,293,291,290,289,287,286
    dw 285,284,282,281,280,279,278,277,275,274
    dw 273,272,271,270,269,267,266,265,264,263
    dw 262,261,260,259,258,257
