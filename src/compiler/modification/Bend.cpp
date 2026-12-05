#include "Bend.h"
#include "compiler/context/IContext.h"
#include <algorithm>
#include <com/literals.hpp>
#include <com/tools.h>

namespace compiler
{

    void Bend::perform(IContextPtr, Events &events)
    {
        using namespace com;
        prepareValues();
        if (events.empty())
        {
            return;
        }
        // copy: events.push_back below may reallocate and invalidate a reference into events
        const auto duration = events.front().duration;
        if (duration == 0)
        {
            return;
        }
        double b = 0.5;
        double e = value;
        if (mode == From)
        {
            b = value;
            e = 0.5;
        }
        double c = e - b;
        double d = static_cast<double>(duration);
        for (double t = 0; t < duration; t += static_cast<double>(1.0_N64))
        {
            double x = c * t / d + b;
            documentModel::Event pitchBendEvent;
            pitchBendEvent.type = documentModel::Event::PitchBend;
            pitchBendEvent.pitchBendValue = x;
            pitchBendEvent.offset = t;
            events.push_back(pitchBendEvent);
        }
        documentModel::Event finalResetPitchBend;
        finalResetPitchBend.type = documentModel::Event::PitchBend;
        finalResetPitchBend.pitchBendValue = 0.5;
        finalResetPitchBend.offset = duration + 1;
        events.push_back(finalResetPitchBend);
    }

    void Bend::prepareValues()
    {
        if (parameters[argumentNames.Bend.BendTo].strValue() != FM_BEND_ALTERNAIVE_PARAM_VALUE_NOT_SET)
        {
            value = parameters[argumentNames.Bend.BendTo].value<int>() / 100.;
            mode = To;
            return;
        }
        if (parameters[argumentNames.Bend.BendFrom].strValue() != FM_BEND_ALTERNAIVE_PARAM_VALUE_NOT_SET)
        {
            value = parameters[argumentNames.Bend.BendFrom].value<int>() / 100.;
            mode = From;
            return;
        }

        value = parameters[argumentNames.Bend.Value].value<int>() / 100.;
        auto modestr = parameters[argumentNames.Bend.Mode].value<com::String>();
        if (modestr == FM_STRING("from"))
        {
            mode = From;
        }
        else
        {
            mode = To;
        }
    }

}