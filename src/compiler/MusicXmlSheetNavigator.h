#pragma once

#include "SheetNavigator.h"

namespace compiler
{
	class MusicXmlSheetNavigator : public SheetNavigator
	{
	public:
		virtual ~MusicXmlSheetNavigator() = default;

	protected:
		/// cues are instructions here, e.g. "musicxml-clef-bass", a number would make them invalid
		virtual void renameIfCueReappears(CueEventCountMap &, documentModel::Event &) override {}
	};
}
