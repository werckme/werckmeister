#pragma once

#include "AContext.h"
#include "forward.hpp"
#include <map>
#include <vector>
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

		struct VoiceMetaData : compiler::VoiceMetaData
		{
			com::Ticks positionOffset = 0;
		};
		struct TrackMetaData : compiler::TrackMetaData
		{
			AInstrumentDefPtr instrument;
		};
		virtual TrackId createTrackImpl() override;
		virtual VoiceId createVoiceImpl() override;
		virtual void renderPitch(const documentModel::PitchDef &pitch, com::Ticks absolutePosition, double velocity, com::Ticks duration) override;
		virtual void renderPitchbend(double value, com::Ticks absolutePosition) override;
		virtual void startEvent(const documentModel::PitchDef &pitch, com::Ticks absolutePosition, double velocity) override;
		virtual void stopEvent(const documentModel::PitchDef &pitch, com::Ticks absolutePosition) override;
		/**
		 * sends note off to all pitches where its tie process wasn't completed yet
		 */
		virtual void stopAllPendingTies() override;		
		virtual void defineInstrumentSection(const com::String &uname, std::list<com::String> &sectionInstrumentUNames);
		virtual void setInstrument(const com::String &uname) override;
		virtual void setTempo(double bpm) override;
		virtual void setVolume(double volume, com::Ticks relativePosition = 0) override;
		virtual void setPan(double val) override;
		virtual void addCue(const com::String &text, com::Ticks absolutePosition) override;
		virtual void setSignature(int upper, int lower) override;
		/**
		 * sends a custom meta event containing a device name
		 */
		virtual AInstrumentDefPtr getInstrumentDef(const com::String &uname) override;
		virtual AInstrumentDefPtr currentInstrumentDef() override;
		const InstrumentDefs &instrumentDefs() const { return this->instrumentDefs_; }
		virtual IContextPtr createNewContext() const override;
		virtual void clear() override;
		virtual compiler::ICompilerVisitorPtr compilerVisitor() const override { return _compilerVisitor; }
		virtual void setContinuousController(int controllerNumber, int value, com::Ticks relativePosition = 0, int prio = -1) override {};
		virtual void setSysex(const com::Byte* data, size_t length, com::Ticks relativePosition = 0, int prio = -1) override {};

	protected:
		virtual Base::VoiceMetaDataPtr createVoiceMetaData() override;
		virtual Base::TrackMetaDataPtr createTrackMetaData() override;
		void addInstrumentDef(const com::String &uname, AInstrumentDefPtr def);
		virtual TrackId createMasterTrack() override;
		void setInstrument(std::shared_ptr<InstrumentSectionDef> def);

	private:
		InstrumentDefs instrumentDefs_;
	};
	typedef std::shared_ptr<MusicXmlContext> MusicXmlContextPtr;
}

