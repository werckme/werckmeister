#pragma once

#include <documentModel/objects/ChordDef.h>
#include <documentModel/SheetDef.h>
#include "IDefinitionsServer.h"
#include <documentModel/Document.h>
#include <unordered_map>
#include <forward.hpp>
#include <compiler/IPreprocessor.h>
#include <compiler/ICompilerVisitor.h>

namespace compiler
{

	class DefinitionsServer : public IDefinitionsServer
	{
	private:
	public:
		DefinitionsServer(documentModel::DocumentPtr document, ICompilerVisitorPtr compilerVisitor)
			: document_(document), compilerVisitor_(compilerVisitor) 
		{
		}
		typedef com::String SheetTemplateName;
		typedef com::String PhraseDefName;
		typedef com::String PartName;
		typedef documentModel::SheetTemplate SheetTemplate;
		typedef documentModel::DocumentConfig PhraseDef;
		typedef std::unordered_map<SheetTemplateName, SheetTemplate> SheetTemplates;
		typedef std::unordered_map<PhraseDefName, PhraseInfo> PhraseDefs;
		virtual ~DefinitionsServer() = default;
		virtual documentModel::SheetTemplate getSheetTemplate(const com::String &name) override;
		virtual ConstChordValueType getChord(const com::String &name) override;
		virtual ConstPitchDefValueType getAlias(const com::String &alias) override;
		virtual ConstPhraseDefValueType getPhrase(const com::String &name) override;
		virtual documentModel::PitchDef resolvePitch(const documentModel::PitchDef &pitch) override;
		virtual com::String defaultSheetTemplateName() const override { return "?"; }
		virtual void degreeToAbsoluteNote(IContextPtr context, const Event &chordEvent, const Event &degreeEvent, Event &outEvent, bool throwIfChordNotFound = true) override;
		virtual void degreeToAbsoluteNote(const VoicingStrategies &voicingStrategies, const TimeInfo &timeInfo, const Event &chordEvent, const Event &degreeEvent, Event &outEvent, bool throwIfChordNotFound = true, bool visitVisitors = true) override;
	protected:
		SheetTemplates &sheetTemplates();
		PhraseDefs &phraseDefs();

	private:
		IContextPtr tmpContext = nullptr;
		void prepareTemplateDefinitions();
		void preparePhraseDefinitions();
		VoicingStrategy::Pitches degreeToAbsoluteNoteImpl(const documentModel::Event &chord, const documentModel::ChordDef &def, const VoicingStrategy::Pitches &absolutePitches);
		SheetTemplate *findSheetTemplate(const com::String &sheetTemplateName);
		std::unique_ptr<SheetTemplates> sheetTemplates_;
		std::unique_ptr<PhraseDefs> phraseDefs_;
		documentModel::DocumentPtr document_;
		ICompilerVisitorPtr compilerVisitor_;
	};

}
