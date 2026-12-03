-- A "drop" voicing, well known from jazz piano and guitar:
-- one voice of a close chord is dropped one octave down.
--   drop 2: the second highest voice
--   drop 3: the third highest voice
-- The file name is the name of the strategy: /voicingStrategy: drop/

require "lua/com/com"

parameters = {
    { name="voice", default="2" }
}

-- chord:   the chord (name, degrees)
-- pitches: the pitches to arrange, one entry per degree in the template
-- params:  the parameters, all values are strings
function solve(chord, pitches, params)
    local voice = tonumber(params.voice)
    -- sort from low to high
    table.sort(pitches, function(a, b) return toMidiPitch(a) < toMidiPitch(b) end)
    local dropped = pitches[#pitches - voice + 1]
    if dropped ~= nil then
        dropped.octave = dropped.octave - 1
    end
    return pitches
end
