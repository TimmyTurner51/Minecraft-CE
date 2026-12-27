-- Generated for this MCRAY7.map. Observe completed game frames, not LCD refresh.
-- Load once with --lua-script or via the Scripting dock. No key injection.
local swaps=dbg.hitCounter(0xD1AA47)
local rows=dbg.hitCounter(0xD21578)
local zoom=0xD0EEFE
local started,ns,nr,active,last=0,0,0,false,nil
local function status(s) gui.status("MCRAY7  |  "..s) end
status("PRGM worlds   |   6 pan   |   7 high   |   8 overlook   |   9 home   |   0 coords")
local timer=emu.every(100,function(e)
    local n,r=swaps:reset(),rows:reset()
    local z=mem.readByte(zoom)
    if z~=2 and z~=4 and z~=8 then return end
    local res=("%d x %d"):format(320//z,240//z)
    if z==8 then res="Detail 80" end
    if r>0 or n>0 then
        if not active then
            started=last or e.time
            active=true
        end
        ns=ns+n
        nr=nr+r
        if e.time-started>=2000 then
            local msg=("%s  |  %.2f game FPS  |  %d draws in %.2f s"):format(res,ns*1000/(e.time-started),ns,(e.time-started)/1000)
            status(msg)
            print(msg.." | "..nr.." ray rows")
            ns,nr,started=0,0,e.time
        end
    elseif active then
        status(res.."  |  PRGM worlds   |   6 pan   |   7 high   |   8 overlook   |   9 home   |   0 coords")
        active=false
        ns,nr=0,0
    end
    last=e.time
end)
cemu.onUnload(function() emu.cancel(timer) end)
