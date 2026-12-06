parameters = {}

function perform(events, params, timeinfo)
    if events[1].pitches[1].pitch == 0 then
        table.insert(events[1].tags, "mute")
    end
    return events
end
