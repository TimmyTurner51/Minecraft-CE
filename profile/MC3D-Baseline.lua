-- MC3D Sep 18 release only. 43,207 bytes; pair with its original MC3D.map.
-- Load after game start in CEmu v3. No breakpoints, memory writes or input.
local ranges = {
 {0xD1AAF0,0xD1B0C8,"math"},{0xD1B0C8,0xD1C964,"libc"},
 {0xD1DE0E,0xD1DFB4,"Cspan"},{0xD1DFB4,0xD1EF04,"setup"},
 {0xD1EF04,0xD1FC81,"faces"},{0xD1FC81,0xD20512,"clip"},
 {0xD20512,0xD21BA7,"project"},{0xD21BA7,0xD222C9,"bands"},
 {0xD222C9,0xD2277C,"edges"},{0xD2277C,0xD22E99,"spanPrep"},
 {0xD22E99,0xD232FB,"coarse"},{0xD232FB,0xD23490,"advance"},
 {0xD23490,0xD2394B,"present"},{0xD2394B,0xD23F32,"pick"},
 {0xD249C8,0xD24B24,"ASMspan"},{0xD24B24,0xD24CB1,"transform"} }
local counts, hits, names = {},{},{}
for _,r in ipairs(ranges) do counts[r[3]]=0 end
counts.other=0
local function u16(a) return mem.readByte(a)+256*mem.readByte(a+1) end
if u16(0xD1AA3F)==0 or u16(0xD06C5C)~=80 or u16(0xD06C5F)~=60 then
 print("Start the original MC3D build at 80x60 first.") return
end
for i,p in ipairs({{"swaps",0xD1AA3E},{"transforms",0xD24B24},{"Cspans",0xD1DE0E},{"ASMspans",0xD249C8},{"coarse",0xD22E99},{"edgeTests",0xD22300},{"triangleCopies",0xD21B3D},{"mul32",0xD1AF55},{"div32",0xD1ACF8},{"band",0xD21DA0}}) do
 hits[i]=dbg.hitCounter(p[2]) names[i]=p[1]
end
local n,t0,frames=0,nil,0
local function report(msg) print("MC3D-PROFILE "..msg) gui.status(msg) end
report(("Sampling %dx%d, %d faces, %d triangles"):format(u16(0xD06C5C),u16(0xD06C5F),u16(0xD06C92),u16(0xD07A94)))
emu.every(1,function(e)
 local pc=cpu.registers.PC
 if not t0 then t0=e.time end
 n=n+1
 local key="other"
 for _,r in ipairs(ranges) do if pc>=r[1] and pc<r[2] then key=r[3] break end end
 counts[key]=counts[key]+1
 if e.time-t0>=45000 then
  local results={}
  for _,r in ipairs(ranges) do results[#results+1]=r[3].."="..counts[r[3]] end
  report(("samples=%d ms=%.1f "):format(n,e.time-t0)..table.concat(results," ").." other="..counts.other)
  results={}
  for i,c in ipairs(hits) do results[i]=names[i].."="..c:reset() end
  report(table.concat(results," "))
  return false
 end
end)

