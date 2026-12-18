-- Phazerville RC1 | Crow 4.0.5 | Quadrants in B (MIDI + I2C)
-- Run with "druid run phz.lua". No automatic notes or writes.
-- Keep this block above your music code. Use one copy per script.
local playing = false
do
  local address = 0x45 -- change to 0x46 only if also selected on the module
  local phz = {}
  local pending, pulse
  local previous = ii.event_raw

  local function slot(n)
    assert(type(n) == "number" and n >= 1 and n <= 32 and n % 1 == 0,
           "use a mapping number from 1 to 32")
    return n
  end

  local function write(op, n, value)
    assert(not pending, "wait for the read event")
    local word = value % 65536
    ii.raw(address, string.char(op, 0, slot(n), 0, 0, math.floor(word/256), word%256))
  end

  function phz.cv(n, volts)
    assert(type(volts) == "number" and volts >= -5 and volts <= 10, "expected -5 to 10 V")
    assert(n ~= pulse, "wait for pulse or use gate(n, 0)")
    local code = math.floor(math.abs(volts)*16384/10 + 0.5)
    write(3, n, volts < 0 and -code or code)
  end

  function phz.norm(n, x)
    assert(type(x) == "number" and x >= 0 and x <= 1, "expected a fraction from 0 to 1")
    assert(n ~= pulse, "wait for pulse or use gate(n, 0)")
    write(4, n, math.floor(x*16384 + 0.5))
  end

  local timer
  function phz.gate(n, state)
    slot(n)
    assert(state == 0 or state == 1, "gate expects 0 or 1")
    if n == pulse then
      assert(state == 0, "pulse already active")
      clock.cancel(timer)
      pulse = nil
    end
    phz.cv(n, state*5)
  end

  function phz.pulse(n, seconds)
    seconds = seconds or 0.05
    assert(type(seconds) == "number" and seconds >= 0.01 and seconds <= 60,
           "use 0.01 to 60 seconds")
    assert(not playing and not pulse, "wait for pulse or phrase")
    phz.gate(n, 1)
    pulse = n
    timer = clock.run(function()
      clock.sleep(seconds)
      pulse = nil
      phz.gate(n, 0)
    end)
  end

  -- Output queries follow Crow's .get() / .event(e, value) convention.
  function phz.event(e, v)
    local label = string.format("I%02d ", e.arg)
    if e.valid then print(label .. string.format("%.3f V", v))
    else print(label .. e.error) end
  end

  local function finish(q, valid, reason)
    pending = nil
    local e = {name="cv", arg=q.n, device=1, valid=valid, error=reason}
    phz.event(e, valid and q.code*10/16384 or nil)
  end

  function phz.get(name, n)
    assert(name == "cv", "use get('cv', slot)")
    assert(not playing and not pending and not pulse, "wait for read, pulse or phrase")
    local q = {n=slot(n), op=5}
    pending = q
    q.timer = clock.run(function()
      clock.sleep(1)
      if pending == q then finish(q, false, "timeout") end
    end)
    ii.raw(address, string.char(5, 0, n), 4)
  end

  -- The value and its one-shot validity must be read consecutively.
  ii.event_raw = function(a, cmd, data, arg)
    if a ~= address or (cmd ~= 5 and cmd ~= 6) then
      if previous then return previous(a, cmd, data, arg) end
      return false
    end
    local q = pending
    if q and cmd == q.op then
      if cmd == 5 then
        q.code, q.op = data, 6
        ii.raw(address, string.char(6, 0, q.n), 4)
      else
        clock.cancel(q.timer)
        if data == 1 then finish(q, true)
        else finish(q, false, "invalid output") end
      end
    end
    return true
  end

  function phz.help()
    print(string.format("ii.phz @ 0x%02X   mappings 1..32", address))
    print("ii.phz.cv(n, volts)     input range clips")
    print("ii.phz.norm(n, 0..1)    fraction of range")
    print("ii.phz.gate(n, 0 or 1)  0 or 5 volts")
    print("ii.phz.pulse(n, sec)    default 0.05")
    print("ii.phz.get('cv', n)     output query")
    print("ii.phz.event(e, volts)  check e.valid")
  end

  ii.phz = phz
end

-- Optional four-note example for the guide's I01 pitch and I02 gate patch.
-- Run phz_phrase() once at the prompt. Wait for it to finish before querying.
do
  function phz_phrase()
    assert(not playing, "phrase already playing")
    local p = ii.phz
    p.gate(2, 0)
    playing = true
    clock.run(function()
      for _, semitones in ipairs({0, 3, 7, 12}) do
        p.cv(1, semitones/12)
        clock.sleep(0.05)
        p.gate(2, 1)
        clock.sleep(0.15)
        p.gate(2, 0)
        clock.sleep(0.10)
      end
      p.cv(1, 0)
      playing = false
      print("phrase done")
    end)
  end
end
