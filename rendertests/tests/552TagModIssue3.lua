parameters = {}

function perform(events, params, timeinfo)
    local original = events[1]
    local duration = original.duration / 2
    original.duration = duration
    local generated = {
        type = "note",
        duration = duration,
        offset = duration,
        velocity = original.velocity,
        pitches = {
            { pitch = original.pitches[1].pitch + 7, octave = original.pitches[1].octave }
        },
        tags = { "mute" }
    }
    table.insert(events, generated)
    return events
end
