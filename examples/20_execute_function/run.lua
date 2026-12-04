-- Creates a fast scale run from one note to another.
-- The file name is the name of the function: /call: run/
--
-- A "perform" function changes existing events (see 14_own_mod),
-- an "execute" function creates new events.

require "lua/com/com"

parameters = {
    { name="from" },                    -- e.g. c, f#', bb,
    { name="to" },
    { name="duration", default="1" },   -- the duration of the whole run in quarters
    { name="scale", default="major" },  -- major or chromatic
    { name="key", default="c" }         -- the key of the major scale
}

local Pitches = { c=0, d=2, e=4, f=5, g=7, a=9, b=11 }
local Major = { [0]=true, [2]=true, [4]=true, [5]=true, [7]=true, [9]=true, [11]=true }

-- "f#'" -> MIDI note number
local function toMidi(name)
    local pitch = Pitches[name:sub(1, 1)]
    local octave = 0
    for char in name:sub(2):gmatch(".") do
        if char == "#" then pitch = pitch + 1 end
        if char == "b" then pitch = pitch - 1 end
        if char == "'" then octave = octave + 1 end
        if char == "," then octave = octave - 1 end
    end
    return toMidiPitch({ pitch = pitch, octave = octave })
end

function execute(params, timeinfo, context)
    local from = toMidi(params.from)
    local to = toMidi(params.to)
    local key = toMidi(params.key)
    local step = 1
    if to < from then
        step = -1
    end
    -- collect all notes of the scale between "from" and "to"
    local notes = {}
    for midiPitch = from, to, step do
        if params.scale == "chromatic" or Major[(midiPitch - key) % 12] then
            table.insert(notes, midiPitch)
        end
    end
    -- the events are played one after another, starting at the position of the call
    local events = {}
    for _, midiPitch in ipairs(notes) do
        table.insert(events, {
            type = "note",
            duration = tonumber(params.duration) / #notes,
            pitches = { fromMidiPitch(midiPitch) }
        })
    end
    return events
end
