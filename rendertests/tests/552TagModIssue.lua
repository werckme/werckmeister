parameters = {}

function perform(events, params, timeinfo)
    table.insert(events[1].tags, "mute")
    return events
end
