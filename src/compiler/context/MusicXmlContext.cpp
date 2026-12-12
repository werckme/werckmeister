#include "MusicXmlContext.h"
#include <compiler/Instrument.h>

namespace compiler
{

	namespace
	{
		struct InstrumentDef : public compiler::AInstrumentDef
		{
			virtual ~InstrumentDef() = default;
			virtual void setToContext(IContext *context) override {};
			virtual void renderEvents(SheetEventRenderer *renderer, std::vector<documentModel::Event> &events, const com::String& parentInsrtumentSectionName) override {};
			virtual std::shared_ptr<AInstrumentDef> activeInstrument() override { return shared_from_this(); }
		};
	}

	MusicXmlContext::MusicXmlContext(compiler::IDefinitionsServerPtr definitionsServer,
				ICompilerVisitorPtr compilerVisitor,
				com::ILoggerPtr logger) : Base(definitionsServer, compilerVisitor), _compilerVisitor(compilerVisitor), _logger(logger)
	{
	}	
	MusicXmlContext::TrackId MusicXmlContext::createTrackImpl() 
	{
		return 0;
	}

	MusicXmlContext::VoiceId MusicXmlContext::createVoiceImpl() 
	{
		return 0;
	}

	void MusicXmlContext::renderPitch(const documentModel::PitchDef &pitch, com::Ticks absolutePosition, double velocity, com::Ticks duration) 
	{
	}

	void MusicXmlContext::renderPitchbend(double value, com::Ticks absolutePosition) 
	{
	}

	void MusicXmlContext::startEvent(const documentModel::PitchDef &pitch, com::Ticks absolutePosition, double velocity) 
	{
	}
		 
	void MusicXmlContext::stopEvent(const documentModel::PitchDef &pitch, com::Ticks absolutePosition) 
	{
	}

	void MusicXmlContext::stopAllPendingTies() 
	{
	}
 
	void MusicXmlContext::defineInstrumentSection(const com::String &uname, std::list<com::String> &sectionInstrumentUNames) 
	{
	}

	void MusicXmlContext::setInstrument(const com::String &uname) 
	{
	}
		    
	void MusicXmlContext::setTempo(double bpm) 
	{
	}

	void MusicXmlContext::setVolume(double volume, com::Ticks relativePosition) 
	{
	}

	void MusicXmlContext::setPan(double val) 
	{
	}

	void MusicXmlContext::addCue(const com::String &text, com::Ticks absolutePosition) 
	{
	}

	void MusicXmlContext::setSignature(int upper, int lower) 
	{
	}


	AInstrumentDefPtr MusicXmlContext::getInstrumentDef(const com::String &uname) 
	{
		return std::make_shared<InstrumentDef>();
	}
				    
	AInstrumentDefPtr MusicXmlContext::currentInstrumentDef() 
	{
		return std::make_shared<InstrumentDef>();
	}

	IContextPtr MusicXmlContext::createNewContext() const 
	{
		auto midiContext = std::make_shared<compiler::MusicXmlContext>(
			definitionsServer_,
			_compilerVisitor,
			_logger);
		return midiContext;
	}

	void MusicXmlContext::clear()
	{
	}

	MusicXmlContext::Base::VoiceMetaDataPtr MusicXmlContext::createVoiceMetaData() 
	{
		return std::make_shared<MusicXmlContext::VoiceMetaData>();
	}

	MusicXmlContext::Base::TrackMetaDataPtr MusicXmlContext::createTrackMetaData() 
	{
		return std::make_shared<MusicXmlContext::TrackMetaData>();
	}

	void MusicXmlContext::addInstrumentDef(const com::String &uname, AInstrumentDefPtr def) 
	{
	}

	MusicXmlContext::TrackId MusicXmlContext::createMasterTrack() 
	{
		return 0;
	}

	void MusicXmlContext::setInstrument(std::shared_ptr<InstrumentSectionDef> def) 
	{		
	}

}

