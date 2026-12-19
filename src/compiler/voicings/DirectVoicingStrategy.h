#pragma once

#include "VoicingStrategy.h"

namespace compiler
{

  /**
     * voicing as notated 
     */
  class DirectVoicingStrategy : public VoicingStrategy
  {
  public:
    typedef VoicingStrategy Base;
    virtual ~DirectVoicingStrategy() = default;
    virtual Pitches solve(const documentModel::Event &chord, 
      const documentModel::ChordDef &def, 
      const Pitches &absolutePitches, 
      const documentModel::Event::Tags &tags,
      const TimeInfo &) override;
    com::IHasParameter::ParametersByNames parameters = {};
    virtual ParametersByNames &getParameters() override { return this->parameters; }
  };
}
