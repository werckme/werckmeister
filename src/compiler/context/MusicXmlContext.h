#pragma once

#include "AContext.h"
#include "forward.hpp"
#include <map>
#include <vector>
#include <optional>
#include <com/config.hpp>
#include <com/ILogger.h>
#include <compiler/ICompilerVisitor.h>


namespace compiler
{
	class MusicXmlContext : public AContext
	{
		friend struct InstrumentSectionDef;

	private:
		ICompilerVisitorPtr _compilerVisitor;
		com::ILoggerPtr _logger;

	public:
		typedef AContext Base;
		typedef std::unordered_map<com::String, AInstrumentDefPtr> InstrumentDefs;
		typedef std::vector<AInstrumentDefPtr> InstrumentDefContainer;
		MusicXmlContext(compiler::IDefinitionsServerPtr definitionsServer,
					ICompilerVisitorPtr compilerVisitor,
					com::ILoggerPtr logger);

		struct Note
		{
			com::Ticks position = 0;
			com::Ticks duration = 0;
			documentModel::PitchDef pitch;
		};
		typedef std::vector<Note> Notes;
		struct Clef
		{
			com::String sign;
			int line = 0;
		};
		/**
		 * a cue starting with "musicxml-", e.g. "musicxml-key-c-minor" or "musicxml-clef-bass"
		 */
		struct Cue
		{
			com::Ticks position = 0;
			std::optional<int> fifths;
			std::optional<Clef> clef;
		};
		typedef std::vector<Cue> Cues;
		struct SignatureChange
		{
			com::Ticks position = 0;
			int numerator = 4;
			int denominator = 4;
		};
		typedef std::vector<SignatureChange> SignatureChanges;
		struct VoiceMetaData : compiler::VoiceMetaData
		{
			com::Ticks positionOffset = 0;
			std::map<documentModel::PitchDef, com::Ticks> tieStartPositions;
		};
		struct TrackMetaData : compiler::TrackMetaData
		{
			std::map<VoiceId, Notes> notesPerVoice;
			Cues cues;
		};
		static const com::String CuePrefix;
		static const int MiddleC;
		/**
		 * @throws if text starts with CuePrefix but is not a known musicxml cue
		 * @return false if text is not a musicxml cue
		 */
		static bool parseCue(const com::String &text, Cue &outCue);
		static int toMidiNumber(const documentModel::PitchDef &pitch);
		virtual TrackId createTrackImpl() override;
		virtual VoiceId createVoiceImpl() override;
		virtual void renderPitch(const documentModel::PitchDef &pitch, com::Ticks absolutePosition, double velocity, com::Ticks duration) override;
		using Base::renderPitch;
		virtual void renderPitchbend(double value, com::Ticks absolutePosition) override;
		virtual void startEvent(const documentModel::PitchDef &pitch, com::Ticks absolutePosition, double velocity) override;
		virtual void stopEvent(const documentModel::PitchDef &pitch, com::Ticks absolutePosition) override;
		virtual void defineInstrumentSection(const com::String &uname, std::list<com::String> &sectionInstrumentUNames);
		virtual void setInstrument(const com::String &uname) override;
		virtual void setTempo(double bpm) override;
		virtual void setVolume(double volume, com::Ticks relativePosition = 0) override;
		virtual void setPan(double val) override;
		virtual void addCue(const com::String &text, com::Ticks absolutePosition) override;
		virtual void setSignature(int upper, int lower) override;
		virtual AInstrumentDefPtr getInstrumentDef(const com::String &uname) override;
		virtual AInstrumentDefPtr currentInstrumentDef() override;
		const InstrumentDefs &instrumentDefs() const { return this->instrumentDefs_; }
		virtual IContextPtr createNewContext() const override;
		virtual void clear() override;
		virtual compiler::ICompilerVisitorPtr compilerVisitor() const override { return _compilerVisitor; }
		virtual void setContinuousController(int controllerNumber, int value, com::Ticks relativePosition = 0, int prio = -1) override {};
		virtual void setSysex(const com::Byte* data, size_t length, com::Ticks relativePosition = 0, int prio = -1) override {};
		/**
		 * the ids of all created tracks in order of their creation
		 */
		const std::vector<TrackId> &trackIds() const { return trackIds_; }
		std::shared_ptr<const TrackMetaData> musicXmlTrackMetaData(TrackId trackId) const;
		const SignatureChanges &signatureChanges() const { return signatureChanges_; }

	protected:
		virtual Base::VoiceMetaDataPtr createVoiceMetaData() override;
		virtual Base::TrackMetaDataPtr createTrackMetaData() override;
		void addInstrumentDef(const com::String &uname, AInstrumentDefPtr def);
		void setInstrument(std::shared_ptr<InstrumentSectionDef> def);

	private:
		InstrumentDefs instrumentDefs_;
		AInstrumentDefPtr instrumentDef_;
		std::vector<TrackId> trackIds_;
		SignatureChanges signatureChanges_;
		VoiceId nextVoiceId_ = 0;
	};
	typedef std::shared_ptr<MusicXmlContext> MusicXmlContextPtr;
}
