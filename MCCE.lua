-- Generated for this MCCE.map. Observe completed game frames, not LCD refresh.
-- Load once with --lua-script or via the Scripting dock. No key injection.
local swaps=dbg.hitCounter(0xD1AA46)
local rows=dbg.hitCounter(0xD2A6C6)
local zoom=0xD0DA39
local ui,step,live=0xD123DA,0xD123DB,0xD123E6
local previous
local started,ns,nr,active,last=0,0,0,false,nil
local function status(s) gui.status("MCCE  |  "..s) end
status("1 New world  |  2 Load world  |  3 Settings  |  4 Quit")
local timer=emu.every(100,function(e)
    local n,r=swaps:reset(),rows:reset()
    local z=mem.readByte(zoom)
    if z~=2 and z~=4 and z~=8 and z~=10 then return end
    local menu=mem.readByte(ui)==1
    local title=menu and mem.readByte(step)==0 and mem.readByte(step+1)==0 and mem.readByte(step+2)==0
    local mode=title and "Title" or (menu and (mem.readByte(live)==1 and "Live" or "Paused") or "Play")
    if mode~=previous then
        ns,nr,active,last,previous=0,0,false,e.time,mode
        if title then status("1 New world  |  2 Load world  |  3 Settings  |  4 Quit")
        elseif menu then status(mode.."  |  CLEAR Back")
        else status("1 pack  |  2 craft  |  VARS settings  |  PRGM worlds") end
    end
    if title or mode=="Paused" then return end
    local res=("%d x %d"):format(320//z,240//z)
    if z==8 then res="Detail 80" end
    if z==10 then res=mem.readByte(0xD0E1B8)==1 and "Detail 64x32" or "Detail 64x48" end
    if menu then res="Live menu" end
    if r>0 or n>0 then
        if not active then
            started=last or e.time
            active=true
        end
        ns=ns+n
        nr=nr+r
        if e.time-started>=2000 then
            local msg=("%s  |  %.2f FPS  |  %d draws in %.2f s"):format(res,ns*1000/(e.time-started),ns,(e.time-started)/1000)
            status(msg)
            print(msg.." | "..nr.." ray rows")
            ns,nr,started=0,0,e.time
        end
    elseif active then
        status(menu and "Live menu  |  CLEAR Back" or res.."  |  1 pack  |  2 craft  |  VARS settings  |  PRGM worlds")
        active=false
        ns,nr=0,0
    end
    last=e.time
end)
cemu.onUnload(function() emu.cancel(timer) end)
