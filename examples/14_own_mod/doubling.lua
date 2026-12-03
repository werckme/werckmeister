-- doubling: plays every note a second time, shifted by an interval.
--
-- The file name is also the name of the mod: /mod: doubling/

require "lua/com/com"

-- the parameters of the mod: /mod: doubling _interval=-12 _velocity=60/
parameters = {
    -- the interval in semitones, e.g. 12 = one octave up, -12 = one octave down
    { name="interval", default="12" },
    -- the velocity of the doubled note, in percent of the original note
    { name="velocity", default="60" }
}

-- perform gets the events of the voice and returns the events to be played
function perform(events, params, timeinfo)
    local interval = tonumber(params.interval)
    local velocity = tonumber(params.velocity) / 100
    local result = {}
    for _, event in ipairs(events) do
        table.insert(result, event)
        if event.type == "note" then
            local doubled = deepcopy(event)
            doubled.velocity = event.velocity * velocity
            for _, pitch in ipairs(doubled.pitches) do
                local shifted = fromMidiPitch(toMidiPitch(pitch) + interval)
                pitch.pitch = shifted.pitch
                pitch.octave = shifted.octave
            end
            table.insert(result, doubled)
        end
    end
    return result
end
