#include "MusicXmlRenderer.h"
#include <compiler/context/MusicXmlContext.h>
#include <compiler/error.hpp>
#include <com/XmlWriter.h>
#include <com/config.hpp>
#include <algorithm>
#include <cmath>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace compiler
{
	namespace
	{
		typedef long long Divisions;
		// 2^5 * 3^2 * 5 * 7: enough for 128th notes and all tuplets werckmeister knows
		const Divisions MaxDivisionsPerQuarter = 10080;

		struct NoteValue
		{
			const char *type = "";
			int dots = 0;
			int actualNotes = 1;
			int normalNotes = 1;
			int beams = 0;
			Divisions duration = 0;
			bool isTuplet() const { return actualNotes != normalNotes; }
		};

		/**
		 * splits a duration into a sequence of writable note values
		 */
		class NoteValues
		{
		public:
			explicit NoteValues(Divisions divisionsPerQuarter)
			{
				const char *types[] = {"whole", "half", "quarter", "eighth", "16th", "32nd", "64th", "128th"};
				struct Modifier
				{
					Divisions multiplier;
					Divisions divisor;
					int dots;
					int actualNotes;
					int normalNotes;
				};
				// the order defines which value wins if two of them have the same duration
				const Modifier modifiers[] = {
					{1, 1, 0, 1, 1},
					{3, 2, 1, 1, 1},
					{7, 4, 2, 1, 1},
					{2, 3, 0, 3, 2},
					{4, 5, 0, 5, 4},
					{4, 7, 0, 7, 4},
					{8, 9, 0, 9, 8},
				};
				for (const auto &modifier : modifiers)
				{
					for (size_t typeIndex = 0; typeIndex < std::size(types); ++typeIndex)
					{
						Divisions numerator = 4 * divisionsPerQuarter * modifier.multiplier;
						Divisions denominator = (Divisions(1) << typeIndex) * modifier.divisor;
						if (numerator % denominator != 0)
						{
							continue;
						}
						NoteValue value;
						value.type = types[typeIndex];
						value.dots = modifier.dots;
						value.actualNotes = modifier.actualNotes;
						value.normalNotes = modifier.normalNotes;
						value.beams = std::max(0, static_cast<int>(typeIndex) - 2);
						value.duration = numerator / denominator;
						byDuration_.insert({value.duration, value});
					}
				}
			}

			std::vector<NoteValue> split(Divisions duration) const
			{
				std::vector<NoteValue> result;
				while (duration > 0)
				{
					auto exact = byDuration_.find(duration);
					if (exact != byDuration_.end())
					{
						result.push_back(exact->second);
						break;
					}
					const NoteValue *next = largestBelow(duration, false);
					if (next == nullptr)
					{
						next = largestBelow(duration, true);
					}
					if (next == nullptr)
					{
						// can only happen if the positions had to be rounded
						if (result.empty())
						{
							NoteValue value = byDuration_.begin()->second;
							value.duration = duration;
							result.push_back(value);
						}
						else
						{
							result.back().duration += duration;
						}
						break;
					}
					result.push_back(*next);
					duration -= next->duration;
				}
				return result;
			}

		private:
			const NoteValue *largestBelow(Divisions duration, bool allowTuplets) const
			{
				auto it = byDuration_.lower_bound(duration);
				while (it != byDuration_.begin())
				{
					--it;
					if (allowTuplets || !it->second.isTuplet())
					{
						return &it->second;
					}
				}
				return nullptr;
			}
			std::map<Divisions, NoteValue> byDuration_;
		};

		struct XmlPitch
		{
			const char *step;
			int alter;
			int octave = 0;
		};

		int floorDiv(int a, int b)
		{
			return a / b - ((a % b != 0) && ((a < 0) != (b < 0)));
		}

		int keyAlter(char step, int fifths)
		{
			static const std::string sharpOrder = "FCGDAEB";
			int index = static_cast<int>(sharpOrder.find(step));
			if (fifths > 0)
			{
				return index < fifths ? 1 : 0;
			}
			return 6 - index < -fifths ? -1 : 0;
		}

		XmlPitch toXmlPitch(int midiNumber, int fifths)
		{
			static const struct { const char *step; int semitones; } naturals[] = {{"C", 0}, {"D", 2}, {"E", 4}, {"F", 5}, {"G", 7}, {"A", 9}, {"B", 11}};
			static const XmlPitch sharps[] = {{"C", 0}, {"C", 1}, {"D", 0}, {"D", 1}, {"E", 0}, {"F", 0}, {"F", 1}, {"G", 0}, {"G", 1}, {"A", 0}, {"A", 1}, {"B", 0}};
			static const XmlPitch flats[] = {{"C", 0}, {"D", -1}, {"D", 0}, {"E", -1}, {"E", 0}, {"F", 0}, {"G", -1}, {"G", 0}, {"A", -1}, {"A", 0}, {"B", -1}, {"B", 0}};
			int pitchClass = ((midiNumber % 12) + 12) % 12;
			// a note of the key is spelled as the key signature does, e.g. cb in gb major
			for (const auto &natural : naturals)
			{
				int alter = keyAlter(natural.step[0], fifths);
				int octave = floorDiv(midiNumber - alter, 12) - 1;
				if ((natural.semitones + alter + 12) % 12 == pitchClass && octave >= 0)
				{
					return {natural.step, alter, octave};
				}
			}
			XmlPitch result = fifths < 0 ? flats[pitchClass] : sharps[pitchClass];
			result.octave = floorDiv(midiNumber, 12) - 1;
			return result;
		}

		struct Measure
		{
			com::Ticks start = 0;
			com::Ticks length = 0;
			int numerator = 4;
			int denominator = 4;
			bool signatureChanged = false;
		};
		typedef std::vector<Measure> Measures;

		Measures buildMeasures(MusicXmlContext::SignatureChanges signatureChanges, com::Ticks endPosition)
		{
			std::stable_sort(signatureChanges.begin(), signatureChanges.end(), [](const auto &a, const auto &b)
							 { return a.position < b.position; });
			Measures measures;
			int numerator = 4;
			int denominator = 4;
			size_t changeIndex = 0;
			com::Ticks position = 0;
			do
			{
				bool changed = measures.empty();
				while (changeIndex < signatureChanges.size() && signatureChanges[changeIndex].position <= position + AContext::TickTolerance)
				{
					const auto &change = signatureChanges[changeIndex++];
					changed |= change.numerator != numerator || change.denominator != denominator;
					numerator = change.numerator;
					denominator = change.denominator;
				}
				if (numerator <= 0 || denominator <= 0)
				{
					FM_THROW(Exception, "invalid signature: " + std::to_string(numerator) + "/" + std::to_string(denominator));
				}
				Measure measure;
				measure.start = position;
				measure.length = com::PPQ * 4.0 / denominator * numerator;
				measure.numerator = numerator;
				measure.denominator = denominator;
				measure.signatureChanged = changed;
				measures.push_back(measure);
				position += measure.length;
			} while (position < endPosition - AContext::TickTolerance);
			return measures;
		}

		/**
		 * @return the smallest number of divisions per quarter, which allows to write all positions without rounding
		 */
		Divisions findDivisionsPerQuarter(const std::vector<com::Ticks> &positions)
		{
			for (Divisions divisions = 1; divisions < MaxDivisionsPerQuarter; ++divisions)
			{
				if (MaxDivisionsPerQuarter % divisions != 0)
				{
					continue;
				}
				bool fits = std::all_of(positions.begin(), positions.end(), [divisions](com::Ticks position)
										{
					auto rounded = std::round(position * divisions / com::PPQ) * com::PPQ / divisions;
					return std::abs(rounded - position) <= AContext::TickTolerance; });
				if (fits)
				{
					return divisions;
				}
			}
			return MaxDivisionsPerQuarter;
		}

		/**
		 * notes of the same voice with the same position and duration
		 */
		struct Chord
		{
			Divisions start = 0;
			Divisions end = 0;
			std::set<int> midiNumbers;
			int fifths = 0;
		};
		/**
		 * a sequence of non overlapping chords, will be written as one MusicXML voice
		 */
		typedef std::vector<Chord> Layer;

		struct WrittenNote
		{
			XmlPitch pitch;
			const char *accidental = nullptr;
		};

		/**
		 * a rest, a note or a chord with a single note value
		 */
		struct Element
		{
			Divisions start = 0;
			NoteValue value;
			std::vector<WrittenNote> notes;
			bool tieStop = false;
			bool tieStart = false;
			std::vector<const char *> beams;
			bool isRest() const { return notes.empty(); }
		};
		typedef std::vector<Element> Elements;

		const char *accidentalName(int alter)
		{
			return alter == 0 ? "natural" : alter > 0 ? "sharp" : "flat";
		}

		/**
		 * an accidental is valid for all voices of the measure, but only for its own octave
		 */
		void assignAccidentals(std::vector<Elements> &voices, int fifths)
		{
			typedef std::pair<std::string, int> StaffPosition;
			std::map<Divisions, std::map<StaffPosition, std::vector<WrittenNote *>>> notesByTime;
			for (auto &elements : voices)
			{
				for (auto &element : elements)
				{
					if (element.tieStop)
					{
						continue;
					}
					for (auto &note : element.notes)
					{
						notesByTime[element.start][{note.pitch.step, note.pitch.octave}].push_back(&note);
					}
				}
			}
			std::map<StaffPosition, std::optional<int>> validAlters;
			for (auto &[time, notesByPosition] : notesByTime)
			{
				for (auto &[staffPosition, notes] : notesByPosition)
				{
					int alter = notes.front()->pitch.alter;
					bool isAmbiguous = std::any_of(notes.begin(), notes.end(), [alter](const WrittenNote *note)
												   { return note->pitch.alter != alter; });
					if (isAmbiguous)
					{
						for (auto *note : notes)
						{
							note->accidental = accidentalName(note->pitch.alter);
						}
						validAlters[staffPosition] = std::nullopt;
						continue;
					}
					auto valid = validAlters.insert({staffPosition, keyAlter(staffPosition.first[0], fifths)}).first;
					if (valid->second != alter)
					{
						notes.front()->accidental = accidentalName(alter);
						valid->second = alter;
					}
				}
			}
		}

		void beamGroup(const std::vector<Element *> &group)
		{
			if (group.size() < 2)
			{
				return;
			}
			for (size_t index = 0; index < group.size(); ++index)
			{
				for (int level = 1; level <= group[index]->value.beams; ++level)
				{
					bool hasPrevious = index > 0 && group[index - 1]->value.beams >= level;
					bool hasNext = index + 1 < group.size() && group[index + 1]->value.beams >= level;
					const char *beam = hasPrevious && hasNext ? "continue"
									   : hasPrevious		  ? "end"
									   : hasNext			  ? "begin"
									   : index == 0			  ? "forward hook"
															  : "backward hook";
					group[index]->beams.push_back(beam);
				}
			}
		}

		/**
		 * connects neighboring notes within the same beat, rests interrupt a beam
		 */
		void assignBeams(Elements &elements, const Measure &measure, Divisions measureStart, Divisions divisionsPerQuarter)
		{
			const bool isCompound = measure.denominator >= 8 && measure.numerator > 3 && measure.numerator % 3 == 0;
			// beats are counted in 1/unit notes, so 5/8 becomes 2+3 and 7/8 2+2+3
			const int unit = std::max(4, measure.denominator);
			const int unitsPerBeat = unit == 4 ? 1 : isCompound ? 3 : 2;
			const Divisions numberOfBeats = std::max(1, measure.numerator * unit / measure.denominator / unitsPerBeat);
			std::vector<Element *> group;
			std::pair<bool, Divisions> groupId;
			Divisions tupletEnd = 0;
			for (auto &element : elements)
			{
				const auto &value = element.value;
				// a tuplet longer than a beat, e.g. 5 eighths in a half, must not be split at the beat
				Divisions tupletLength = value.isTuplet() ? value.duration * value.actualNotes : 0;
				bool isLongTuplet = tupletLength * unit > 4 * divisionsPerQuarter * unitsPerBeat;
				if (isLongTuplet && element.start >= tupletEnd)
				{
					tupletEnd = element.start + tupletLength;
				}
				Divisions beat = (element.start - measureStart) * unit / (4 * divisionsPerQuarter * unitsPerBeat);
				std::pair<bool, Divisions> id = element.start < tupletEnd ? std::make_pair(true, tupletEnd)
																		  : std::make_pair(false, std::min(beat, numberOfBeats - 1));
				bool canBeBeamed = !element.isRest() && value.beams > 0;
				if (!canBeBeamed || id != groupId)
				{
					beamGroup(group);
					group.clear();
				}
				groupId = id;
				if (canBeBeamed)
				{
					group.push_back(&element);
				}
			}
			beamGroup(group);
		}

		struct AttributeChange
		{
			std::optional<int> fifths;
			std::optional<MusicXmlContext::Clef> clef;
		};

		struct Part
		{
			com::String id;
			com::String name;
			std::vector<Layer> layers;
			std::map<size_t, AttributeChange> attributeChanges;
		};

		class Renderer
		{
		public:
			explicit Renderer(const MusicXmlContext &context) : context_(context) {}

			void render(std::ostream &os)
			{
				collectTracks();
				prepareTimeGrid();
				std::vector<Part> parts;
				for (size_t index = 0; index < tracks_.size(); ++index)
				{
					parts.push_back(createPart(*tracks_[index], index));
				}
				os << "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"no\"?>" << std::endl
				   << "<!DOCTYPE score-partwise PUBLIC \"-//Recordare//DTD MusicXML 4.0 Partwise//EN\" \"http://www.musicxml.org/dtds/partwise.dtd\">" << std::endl;
				com::XmlWriterNode score("score-partwise");
				score.attr("version", "4.0");
				auto &partList = score.open("part-list");
				for (const auto &part : parts)
				{
					partList.open("score-part").attr("id", part.id).open("part-name").text(part.name);
				}
				for (size_t index = 0; index < parts.size(); ++index)
				{
					writePart(score, parts[index], index == 0);
				}
				score.write(os);
				os << std::endl;
			}

		private:
			typedef std::shared_ptr<const MusicXmlContext::TrackMetaData> TrackMetaPtr;

			void collectTracks()
			{
				for (auto trackId : context_.trackIds())
				{
					auto trackMeta = context_.musicXmlTrackMetaData(trackId);
					if (!trackMeta)
					{
						continue;
					}
					bool hasNotes = std::any_of(trackMeta->notesPerVoice.begin(), trackMeta->notesPerVoice.end(), [](const auto &voiceAndNotes)
												{ return !voiceAndNotes.second.empty(); });
					if (hasNotes)
					{
						tracks_.push_back(trackMeta);
					}
				}
				if (tracks_.empty())
				{
					// MusicXML needs at least one part
					tracks_.push_back(std::make_shared<MusicXmlContext::TrackMetaData>());
				}
			}

			void prepareTimeGrid()
			{
				com::Ticks endPosition = context_.maxPosition();
				std::vector<com::Ticks> positions;
				for (const auto &track : tracks_)
				{
					for (const auto &[voiceId, notes] : track->notesPerVoice)
					{
						for (const auto &note : notes)
						{
							positions.push_back(note.position);
							positions.push_back(note.position + note.duration);
							endPosition = std::max(endPosition, note.position + note.duration);
						}
					}
				}
				measures_ = buildMeasures(context_.signatureChanges(), endPosition);
				for (const auto &measure : measures_)
				{
					positions.push_back(measure.start);
				}
				divisionsPerQuarter_ = findDivisionsPerQuarter(positions);
				noteValues_ = std::make_unique<NoteValues>(divisionsPerQuarter_);
			}

			Divisions toDivisions(com::Ticks ticks) const
			{
				return std::llround(ticks * divisionsPerQuarter_ / com::PPQ);
			}

			size_t measureIndexAt(com::Ticks position) const
			{
				auto it = std::upper_bound(measures_.begin(), measures_.end(), position + AContext::TickTolerance, [](com::Ticks pos, const Measure &measure)
										   { return pos < measure.start; });
				return it == measures_.begin() ? 0 : static_cast<size_t>(std::distance(measures_.begin(), it) - 1);
			}

			Part createPart(const MusicXmlContext::TrackMetaData &track, size_t index)
			{
				Part part;
				part.id = "P" + std::to_string(index + 1);
				part.name = track.uname.empty() ? "Track " + std::to_string(index + 1) : track.uname;
				long long midiSum = 0;
				long long noteCount = 0;
				for (const auto &[voiceId, notes] : track.notesPerVoice)
				{
					std::map<std::pair<Divisions, Divisions>, std::set<int>> chords;
					for (const auto &note : notes)
					{
						Divisions start = toDivisions(note.position);
						Divisions end = toDivisions(note.position + note.duration);
						if (end <= start)
						{
							continue;
						}
						int midiNumber = MusicXmlContext::toMidiNumber(note.pitch);
						chords[{start, end}].insert(midiNumber);
						midiSum += midiNumber;
						++noteCount;
					}
					std::vector<Layer> voiceLayers;
					for (const auto &[startAndEnd, midiNumbers] : chords)
					{
						Chord chord;
						chord.start = startAndEnd.first;
						chord.end = startAndEnd.second;
						chord.midiNumbers = midiNumbers;
						auto layer = std::find_if(voiceLayers.begin(), voiceLayers.end(), [&chord](const Layer &layer)
												  { return layer.back().end <= chord.start; });
						if (layer == voiceLayers.end())
						{
							voiceLayers.emplace_back();
							layer = voiceLayers.end() - 1;
						}
						layer->push_back(chord);
					}
					part.layers.insert(part.layers.end(), voiceLayers.begin(), voiceLayers.end());
				}
				for (const auto &cue : track.cues)
				{
					auto &change = part.attributeChanges[measureIndexAt(cue.position)];
					if (cue.fifths)
					{
						change.fifths = cue.fifths;
					}
					if (cue.clef)
					{
						change.clef = cue.clef;
					}
				}
				auto &firstMeasure = part.attributeChanges[0];
				if (!firstMeasure.fifths)
				{
					firstMeasure.fifths = 0;
				}
				if (!firstMeasure.clef)
				{
					bool isLowPart = noteCount > 0 && midiSum < MusicXmlContext::MiddleC * noteCount;
					firstMeasure.clef = isLowPart ? MusicXmlContext::Clef{"F", 4} : MusicXmlContext::Clef{"G", 2};
				}
				for (auto &layer : part.layers)
				{
					for (auto &chord : layer)
					{
						chord.fifths = fifthsAt(part, chord.start);
					}
				}
				return part;
			}

			/**
			 * a tied note keeps its spelling, even if the key changes in the meantime
			 */
			int fifthsAt(const Part &part, Divisions position) const
			{
				int fifths = 0;
				for (const auto &[measureIndex, change] : part.attributeChanges)
				{
					if (toDivisions(measures_[measureIndex].start) > position)
					{
						break;
					}
					fifths = change.fifths.value_or(fifths);
				}
				return fifths;
			}

			void writePart(com::XmlWriterNode &score, const Part &part, bool isFirstPart)
			{
				auto &partNode = score.open("part").attr("id", part.id);
				std::vector<size_t> layerCursors(part.layers.size(), 0);
				int fifths = 0;
				for (size_t measureIndex = 0; measureIndex < measures_.size(); ++measureIndex)
				{
					const auto &measure = measures_[measureIndex];
					auto &measureNode = partNode.open("measure").attr("number", std::to_string(measureIndex + 1));
					auto changeIt = part.attributeChanges.find(measureIndex);
					const AttributeChange *change = changeIt != part.attributeChanges.end() ? &changeIt->second : nullptr;
					if (change && change->fifths)
					{
						fifths = *change->fifths;
					}
					if (measureIndex == 0 || measure.signatureChanged || change)
					{
						writeAttributes(measureNode, measure, change, measureIndex == 0);
					}
					if (measureIndex == 0 && isFirstPart)
					{
						writeTempo(measureNode, context_.masterTempo());
					}
					Divisions measureStart = toDivisions(measure.start);
					Divisions measureEnd = toDivisions(measure.start + measure.length);
					std::vector<Elements> voices(part.layers.size());
					for (size_t layerIndex = 0; layerIndex < part.layers.size(); ++layerIndex)
					{
						voices[layerIndex] = createElements(part.layers[layerIndex], layerCursors[layerIndex], measureStart, measureEnd);
						assignBeams(voices[layerIndex], measure, measureStart, divisionsPerQuarter_);
					}
					assignAccidentals(voices, fifths);
					bool anyVoiceWritten = false;
					for (size_t voiceIndex = 0; voiceIndex < voices.size(); ++voiceIndex)
					{
						const auto &elements = voices[voiceIndex];
						if (elements.empty() && voiceIndex > 0)
						{
							continue;
						}
						if (anyVoiceWritten)
						{
							measureNode.open("backup").open("duration").text(std::to_string(measureEnd - measureStart));
						}
						anyVoiceWritten = true;
						int voice = static_cast<int>(voiceIndex) + 1;
						if (elements.empty())
						{
							writeMeasureRest(measureNode, measureEnd - measureStart, voice);
							continue;
						}
						for (const auto &element : elements)
						{
							writeElement(measureNode, element, voice);
						}
					}
				}
			}

			/**
			 * @return the elements of a layer within a measure, empty if there are no notes
			 */
			Elements createElements(const Layer &layer, size_t &cursor, Divisions measureStart, Divisions measureEnd) const
			{
				Elements elements;
				while (cursor < layer.size() && layer[cursor].end <= measureStart)
				{
					++cursor;
				}
				Divisions position = measureStart;
				for (size_t index = cursor; index < layer.size() && layer[index].start < measureEnd; ++index)
				{
					const auto &chord = layer[index];
					Divisions start = std::max(chord.start, measureStart);
					Divisions end = std::min(chord.end, measureEnd);
					addElements(elements, position, start, nullptr);
					addElements(elements, start, end, &chord);
					position = end;
				}
				if (!elements.empty())
				{
					addElements(elements, position, measureEnd, nullptr);
				}
				return elements;
			}

			void addElements(Elements &elements, Divisions start, Divisions end, const Chord *chord) const
			{
				for (const auto &value : noteValues_->split(end - start))
				{
					Element element;
					element.start = start;
					element.value = value;
					start += value.duration;
					if (chord != nullptr)
					{
						element.tieStop = element.start > chord->start;
						element.tieStart = start < chord->end;
						for (int midiNumber : chord->midiNumbers)
						{
							element.notes.push_back({toXmlPitch(midiNumber, chord->fifths)});
						}
					}
					elements.push_back(element);
				}
			}

			void writeAttributes(com::XmlWriterNode &measureNode, const Measure &measure, const AttributeChange *change, bool isFirstMeasure)
			{
				auto &attributes = measureNode.open("attributes");
				if (isFirstMeasure)
				{
					attributes.open("divisions").text(std::to_string(divisionsPerQuarter_));
				}
				if (change && change->fifths)
				{
					attributes.open("key").open("fifths").text(std::to_string(*change->fifths));
				}
				if (measure.signatureChanged)
				{
					attributes.open("time")
						.open("beats").text(std::to_string(measure.numerator)).close()
						.open("beat-type").text(std::to_string(measure.denominator));
				}
				if (change && change->clef)
				{
					auto &clef = attributes.open("clef");
					clef.open("sign").text(change->clef->sign);
					if (change->clef->line > 0)
					{
						clef.open("line").text(std::to_string(change->clef->line));
					}
				}
			}

			void writeTempo(com::XmlWriterNode &measureNode, double bpm)
			{
				std::stringstream ss;
				ss << bpm;
				auto &direction = measureNode.open("direction").attr("placement", "above");
				direction.open("direction-type").open("metronome")
					.open("beat-unit").text("quarter").close()
					.open("per-minute").text(ss.str());
				direction.open("sound").attr("tempo", ss.str());
			}

			void writeMeasureRest(com::XmlWriterNode &measureNode, Divisions duration, int voice)
			{
				auto &note = measureNode.open("note");
				note.open("rest").attr("measure", "yes");
				note.open("duration").text(std::to_string(duration));
				note.open("voice").text(std::to_string(voice));
			}

			void writeElement(com::XmlWriterNode &measureNode, const Element &element, int voice)
			{
				if (element.isRest())
				{
					auto &note = measureNode.open("note");
					note.open("rest");
					writeNoteDetails(note, element, voice, nullptr, false);
					return;
				}
				for (size_t index = 0; index < element.notes.size(); ++index)
				{
					const auto &writtenNote = element.notes[index];
					auto &note = measureNode.open("note");
					if (index > 0)
					{
						note.open("chord");
					}
					auto &pitch = note.open("pitch");
					pitch.open("step").text(writtenNote.pitch.step);
					if (writtenNote.pitch.alter != 0)
					{
						pitch.open("alter").text(std::to_string(writtenNote.pitch.alter));
					}
					pitch.open("octave").text(std::to_string(writtenNote.pitch.octave));
					writeNoteDetails(note, element, voice, writtenNote.accidental, index == 0);
				}
			}

			void writeNoteDetails(com::XmlWriterNode &note, const Element &element, int voice, const char *accidental, bool withBeams)
			{
				const auto &value = element.value;
				note.open("duration").text(std::to_string(value.duration));
				if (element.tieStop)
				{
					note.open("tie").attr("type", "stop");
				}
				if (element.tieStart)
				{
					note.open("tie").attr("type", "start");
				}
				note.open("voice").text(std::to_string(voice));
				note.open("type").text(value.type);
				for (int dot = 0; dot < value.dots; ++dot)
				{
					note.open("dot");
				}
				if (accidental != nullptr)
				{
					note.open("accidental").text(accidental);
				}
				if (value.isTuplet())
				{
					note.open("time-modification")
						.open("actual-notes").text(std::to_string(value.actualNotes)).close()
						.open("normal-notes").text(std::to_string(value.normalNotes));
				}
				for (size_t index = 0; withBeams && index < element.beams.size(); ++index)
				{
					note.open("beam").attr("number", std::to_string(index + 1)).text(element.beams[index]);
				}
				if (element.tieStop || element.tieStart)
				{
					auto &notations = note.open("notations");
					if (element.tieStop)
					{
						notations.open("tied").attr("type", "stop");
					}
					if (element.tieStart)
					{
						notations.open("tied").attr("type", "start");
					}
				}
			}

			const MusicXmlContext &context_;
			std::vector<TrackMetaPtr> tracks_;
			Measures measures_;
			Divisions divisionsPerQuarter_ = 1;
			std::unique_ptr<NoteValues> noteValues_;
		};
	}

	void renderMusicXml(const MusicXmlContext &context, std::ostream &os)
	{
		Renderer renderer(context);
		renderer.render(os);
	}
}
