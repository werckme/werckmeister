#pragma once

#include "ISheetNavigator.h"
#include <unordered_map>

namespace documentModel
{
	struct Event;
}

namespace compiler
{
	/// Is responsible for solving navigation commands such as mark/jump etc.
	class SheetNavigator : public ISheetNavigator
	{
	public:
		virtual ~SheetNavigator() = default;
		virtual void processNavigation(documentModel::Voice &) override;

	protected:
		typedef unsigned int SourcePosition;
		typedef std::unordered_map<SourcePosition, int> CueEventCountMap;
		/// appends a number to the text of a cue, if it was visited before
		virtual void renameIfCueReappears(CueEventCountMap &, documentModel::Event &);

	private:
		void processJumps(documentModel::Voice &);
		void createRepeatJumps(documentModel::Voice &);
	};
}
