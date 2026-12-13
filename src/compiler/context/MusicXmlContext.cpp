#include "MusicXmlContext.h"
#include <compiler/Instrument.h>
#include <compiler/SheetEventRenderer.h>
#include <compiler/error.hpp>
#include <documentModel/objects/Event.h>

namespace compiler
{

	namespace
	{
		struct InstrumentDef : public compiler::AInstrumentDef
		{
			virtual ~InstrumentDef() = default;
			virtual void setToContext(IContext *context) override {};
			// instrument mods are ignored, they change how something sounds, not what is written
			virtual void renderEvents(SheetEventRenderer *renderer, std::vector<documentModel::Event> &events, const com::String&) override
			{
				for (const auto &event : events)
				{
					if (event.isPitchBend() || event.isController())
					{
						continue;
					}
					renderer->_renderEventPitches(event);
				}
			};
			virtual std::shared_ptr<AInstrumentDef> activeInstrument() override { return shared_from_this(); }
		};

		const std::map<com::String, int> MajorKeyFifths = {
			{"cb", -7}, {"gb", -6}, {"db", -5}, {"ab", -4}, {"eb", -3}, {"bb", -2}, {"f", -1},
			{"c", 0}, {"g", 1}, {"d", 2}, {"a", 3}, {"e", 4}, {"b", 5}, {"f#", 6}, {"c#", 7}
		};
		const std::map<com::String, int> MinorKeyFifths = {
			{"ab", -7}, {"eb", -6}, {"bb", -5}, {"f", -4}, {"c", -3}, {"g", -2}, {"d", -1},
			{"a", 0}, {"e", 1}, {"b", 2}, {"f#", 3}, {"c#", 4}, {"g#", 5}, {"d#", 6}, {"a#", 7}
		};
		const std::map<com::String, MusicXmlContext::Clef> Clefs = {
			{"treble", {"G", 2}},
			{"bass", {"F", 4}},
			{"alto", {"C", 3}},
			{"tenor", {"C", 4}},
			{"percussion", {"percussion", 0}},
		};

		bool startsWith(const com::String &str, const com::String &prefix)
		{
			return str.compare(0, prefix.size(), prefix) == 0;
		}

		bool endsWith(const com::String &str, const com::String &suffix)
		{
			return str.size() >= suffix.size() && str.compare(str.size() - suffix.size(), suffix.size(), suffix) == 0;
		}

		int parseKey(const com::String &cueText, const com::String &key)
		{
			const std::map<com::String, int> *fifthsByTonic = nullptr;
			com::String tonic;
			for (const auto &[mode, table] : {std::make_pair(com::String("major"), &MajorKeyFifths), std::make_pair(com::String("minor"), &MinorKeyFifths)})
			{
				if (endsWith(key, mode))
				{
					tonic = key.substr(0, key.size() - mode.size());
					fifthsByTonic = table;
					break;
				}
			}
			if (!tonic.empty() && tonic.back() == '-')
			{
				tonic.pop_back();
			}
			if (fifthsByTonic == nullptr || fifthsByTonic->count(tonic) == 0)
			{
				FM_THROW(Exception, "unknown key in cue \"" + cueText + "\", expected e.g. \"" + MusicXmlContext::CuePrefix + "key-c-major\" or \"" + MusicXmlContext::CuePrefix + "key-f#-minor\"");
			}
			return fifthsByTonic->at(tonic);
		}
	}

	const com::String MusicXmlContext::CuePrefix = "musicxml-";
	const int MusicXmlContext::MiddleC = 60;

	bool MusicXmlContext::parseCue(const com::String &text, Cue &outCue)
	{
		if (!startsWith(text, CuePrefix))
		{
			return false;
		}
		const com::String keyPrefix = CuePrefix + "key-";
		const com::String clefPrefix = CuePrefix + "clef-";
		if (startsWith(text, keyPrefix))
		{
			outCue.fifths = parseKey(text, text.substr(keyPrefix.size()));
			return true;
		}
		if (startsWith(text, clefPrefix))
		{
			auto it = Clefs.find(text.substr(clefPrefix.size()));
			if (it == Clefs.end())
			{
				FM_THROW(Exception, "unknown clef in cue \"" + text + "\", expected one of: treble, bass, alto, tenor, percussion");
			}
			outCue.clef = it->second;
			return true;
		}
		FM_THROW(Exception, "unknown musicxml cue: \"" + text + "\"");
	}

	int MusicXmlContext::toMidiNumber(const documentModel::PitchDef &pitch)
	{
		return MiddleC + pitch.pitch + pitch.octave * com::NotesPerOctave;
	}

	MusicXmlContext::MusicXmlContext(compiler::IDefinitionsServerPtr definitionsServer,
				ICompilerVisitorPtr compilerVisitor,
				com::ILoggerPtr logger) : Base(definitionsServer, compilerVisitor), _compilerVisitor(compilerVisitor), _logger(logger)
				, instrumentDef_(std::make_shared<InstrumentDef>())
	{
	}

	MusicXmlContext::TrackId MusicXmlContext::createTrackImpl()
	{
		TrackId id = static_cast<TrackId>(trackIds_.size());
		trackIds_.push_back(id);
		return id;
	}

	MusicXmlContext::VoiceId MusicXmlContext::createVoiceImpl()
	{
		return nextVoiceId_++;
	}

	std::shared_ptr<const MusicXmlContext::TrackMetaData> MusicXmlContext::musicXmlTrackMetaData(TrackId trackId) const
	{
		return std::dynamic_pointer_cast<const TrackMetaData>(trackMetaData(trackId));
	}

	void MusicXmlContext::renderPitch(const documentModel::PitchDef &pitch, com::Ticks absolutePosition, double, com::Ticks duration)
	{
		auto trackMeta = std::dynamic_pointer_cast<TrackMetaData>(trackMetaData());
		if (!trackMeta)
		{
			FM_THROW(Exception, "meta data = null");
		}
		const int midiNumber = toMidiNumber(pitch);
		// MusicXML octaves range from 0 to 9
		if (midiNumber < 12 || midiNumber > 127)
		{
			FM_THROW(Exception, "pitch out of range for MusicXML, the lowest possible note is c,,,, the highest g'''''");
		}
		Note note;
		note.position = absolutePosition;
		note.duration = duration;
		note.pitch = pitch;
		trackMeta->notesPerVoice[voice()].push_back(note);
	}

	void MusicXmlContext::renderPitchbend(double, com::Ticks)
	{
	}

	void MusicXmlContext::startEvent(const documentModel::PitchDef &pitch, com::Ticks absolutePosition, double velocity)
	{
		Base::startEvent(pitch, absolutePosition, velocity);
		auto meta = std::dynamic_pointer_cast<VoiceMetaData>(voiceMetaData());
		meta->tieStartPositions[pitch] = absolutePosition;
	}

	void MusicXmlContext::stopEvent(const documentModel::PitchDef &pitch, com::Ticks absolutePosition)
	{
		Base::stopEvent(pitch, absolutePosition);
		auto meta = std::dynamic_pointer_cast<VoiceMetaData>(voiceMetaData());
		auto it = meta->tieStartPositions.find(pitch);
		if (it == meta->tieStartPositions.end())
		{
			return;
		}
		auto startPosition = it->second;
		meta->tieStartPositions.erase(it);
		renderPitch(pitch, startPosition, 0, absolutePosition - startPosition);
	}

	void MusicXmlContext::defineInstrumentSection(const com::String &uname, std::list<com::String> &sectionInstrumentUNames)
	{
	}

	void MusicXmlContext::setInstrument(const com::String &uname)
	{
		Base::setInstrument(uname);
		auto trackMeta = trackMetaData();
		if (trackMeta && trackMeta->uname.empty())
		{
			trackMeta->uname = uname;
		}
	}

	void MusicXmlContext::setTempo(double bpm)
	{
		// a tempo change within a voice only changes the playback speed of that voice, it does not change the notation
		bool isMasterTempoValue = !voiceMetaData();
		if (isMasterTempoValue)
		{
			masterTempo(bpm);
		}
	}

	void MusicXmlContext::setVolume(double, com::Ticks)
	{
	}

	void MusicXmlContext::setPan(double)
	{
	}

	void MusicXmlContext::addCue(const com::String &text, com::Ticks absolutePosition)
	{
		Cue cue;
		if (!parseCue(text, cue))
		{
			return;
		}
		auto trackMeta = std::dynamic_pointer_cast<TrackMetaData>(trackMetaData());
		if (!trackMeta)
		{
			return;
		}
		cue.position = absolutePosition;
		trackMeta->cues.push_back(cue);
	}

	void MusicXmlContext::setSignature(int upper, int lower)
	{
		Base::setSignature(upper, lower);
		SignatureChange change;
		change.position = currentPosition();
		change.numerator = upper;
		change.denominator = lower;
		signatureChanges_.push_back(change);
	}

	AInstrumentDefPtr MusicXmlContext::getInstrumentDef(const com::String &)
	{
		return instrumentDef_;
	}

	AInstrumentDefPtr MusicXmlContext::currentInstrumentDef()
	{
		return instrumentDef_;
	}

	IContextPtr MusicXmlContext::createNewContext() const
	{
		return std::make_shared<compiler::MusicXmlContext>(
			definitionsServer_,
			_compilerVisitor,
			_logger);
	}

	void MusicXmlContext::clear()
	{
		Base::clear();
		instrumentDefs_.clear();
		trackIds_.clear();
		signatureChanges_.clear();
		nextVoiceId_ = 0;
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

	void MusicXmlContext::setInstrument(std::shared_ptr<InstrumentSectionDef> def)
	{
	}

}
