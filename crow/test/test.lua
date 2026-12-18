-- Load stock ii/clock Lua modules. Stub the STM32 transport and clock interrupts.
io.stdout:setvbuf("no")
local root=arg[1].."/lua/"
local jobs,rx,frames={},{},{}
function clock_schedule_sleep(id,t) jobs[id]=t end
function clock_cancel(id) jobs[id]=nil end
function c_ii_load(t) t.jf={} t.wsyn={} end
local drop=false
function ii_lead_bytes(addr,s,n)
  assert(addr==0x45 and ((#s==7 and not n) or (#s==3 and n==4)))
  frames[#frames+1]=s
  if drop then return end
  io.write(#s)
  for i=1,#s do io.write(" ",s:byte(i)) end
  io.write("\n")
  local result=io.read()
  if n then table.insert(rx,{addr,s:byte(1),s:byte(2),assert(tonumber(result))})
  else assert(result=="ok") end
end
clock=dofile(root.."clock.lua")
ii=dofile(root.."ii.lua")
local pass=0
ii.event_raw=function(a,c,d,arg) assert(a==0x70 and c==2 and d==3 and arg==4) pass=pass+1 return true end
dofile("crow/phz.lua")
local p=ii.phz
local saved_print=print
local help={}
print=function(s) table.insert(help,s) end
p.help()
print=saved_print
assert(#help==7 and help[1]:match('0x45'))
assert(#frames==0 and ii.jf and ii.wsyn)
ii_LeadRx_handler(0x70,2,4,3)
assert(pass==1)
local last
local function deliver()
  ii_LeadRx_handler(table.unpack(table.remove(rx,1)))
end
local function sleep(t)
  local id,x=next(jobs)
  assert(x==t and not next(jobs,id))
  jobs[id]=nil
  clock.resume(id)
end
local function read(n,value,reason)
  last=nil
  p.get('cv',n)
  assert(not pcall(p.get,'cv',31) and not pcall(p.cv,1,0))
  deliver()
  assert(not last)
  deliver()
  assert(last[1].arg==n and last[1].name=='cv' and last[1].valid==(reason==nil))
  assert(last[1].error==reason and last[2]==value and not next(jobs))
end
p.event=function(e,v) last={e,v} end
for _,v in ipairs({-2.5,0,2.5,0}) do p.cv(1,v) read(32,v) end
p.norm(1,0) read(32,-5)
p.norm(1,1) read(32,5)
p.norm(1,0.5) read(32,0)
for _,g in ipairs({0,1,1,0,1,0}) do p.gate(2,g) read(31,g*9830*10/16384) end
read(1,nil,"invalid output")
drop=true
p.get("cv",32)
sleep(1)
assert(not last[1].valid and last[1].error=="timeout" and last[2]==nil)
drop=false
read(32,0)
p.pulse(2,0.05)
assert(not pcall(p.get,"cv",32) and not pcall(p.pulse,2))
sleep(0.05)
read(31,0)
p.pulse(2)
p.gate(2,0)
assert(not next(jobs))
for _,n in ipairs({0,33,1.5}) do assert(not pcall(p.cv,n,0)) end
assert(not pcall(p.norm,1,2) and not pcall(p.gate,2,2) and not pcall(p.cv,1,-6))
local count=#frames
print=function(s) assert(s=="phrase done") end
phz_phrase()
assert(not pcall(p.get,'cv',32))
for _,v in ipairs({0,410,956,1638}) do
  local s=frames[#frames]
  assert(s:byte(3)==1 and s:byte(6)*256+s:byte(7)==v)
  sleep(0.05)
  assert(frames[#frames]==string.char(3,0,2,0,0,32,0))
  sleep(0.15)
  assert(frames[#frames]==string.char(3,0,2,0,0,0,0))
  sleep(0.10)
end
assert(#frames==count+14)
read(31,0)
read(32,0)
assert(not next(rx) and not next(jobs))
io.write("PASS CV, norm, gate, pulse, async validity, timeout, forwarding, busy guard, phrase, cleanup\n")
