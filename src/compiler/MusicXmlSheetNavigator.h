#pragma once

#include "ISheetNavigator.h"

namespace compiler
{
	/// Is responsible for solving navigation commands such as mark/jump etc.
	class MusicXmlSheetNavigator : public ISheetNavigator
	{
	public:
		virtual ~MusicXmlSheetNavigator() = default;
		virtual void processNavigation(documentModel::Voice &) override {}
	};
}
