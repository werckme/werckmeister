#pragma once

#include <ostream>

namespace compiler
{
	class MusicXmlContext;
	/**
	 * writes the notes collected by a MusicXmlContext as MusicXML (score-partwise).
	 * Every track with at least one note becomes a part.
	 */
	void renderMusicXml(const MusicXmlContext &context, std::ostream &os);
}
