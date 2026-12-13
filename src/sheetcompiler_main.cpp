#include <boost/di.hpp>
#include <iostream>
#include <memory>
#include "SheetCompilerProgram.h"
#include "MusicXmlCompilerProgram.h"
#include <parser/parser.h>
#include <com/werckmeister.hpp>
#include <CompilerProgramOptions.h>
#include <com/ConsoleLogger.h>
#include <compiler/LoggerAndWarningsCollector.h>
#include <compiler/SheetEventRenderer.h>
#include <compiler/SheetTemplateRenderer.h>
#include <compiler/Compiler.h>
#include <compiler/context/MidiContext.h>
#include <compiler/context/MusicXmlContext.h>
#include <compiler/Preprocessor.h>
#include <compiler/EventLogger.h>
#include <documentModel/Document.h>
#include <compiler/DefinitionsServer.h>
#include <com/midi.hpp>
#include <app/MidiFileWriter.h>
#include <app/MusicXmlFileWriter.h>
#include <app/JsonWriter.h>
#include <compiler/DefaultCompilerVisitor.h>
#include <app/TimelineVisitor.hpp>
#include <compiler/SheetNavigator.h>
#include <compiler/MusicXmlSheetNavigator.h>
#include <conductor/ConductionsPerformer.h>
#include "FactoryConfig.h"
#include <compiler/CompoundVisitor.hpp>
#include <compiler/EventInformationServer.h>
#ifdef _MSC_VER
#define _CRTDBG_MAP_ALLOC
#include <stdlib.h>
#include <crtdbg.h>
#endif

typedef compiler::EventLogger<com::ConsoleLogger> LoggerImpl;
typedef compiler::LoggerAndWarningsCollector<com::ConsoleLogger> WarningsCollectorWithConsoleLogger;

int main(int argc, const char **argv)
{
#ifdef _MSC_VER
	_CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);
#endif
	namespace di = boost::di;
	namespace cp = compiler;
	namespace co = conductor;
	namespace pr = parser;
	auto programOptionsPtr = std::make_shared<CompilerProgramOptions>();
	try
	{
		programOptionsPtr->parseProgrammArgs(argc, argv);
	}
	catch (const std::exception &ex)
	{
		std::cerr << ex.what() << std::endl;
		return 1;
	}

	auto documentPtr = std::make_shared<documentModel::Document>();
	auto midiFile = programOptionsPtr->isMusicXmlMode() ? nullptr : com::getWerckmeister().createMidi();
	bool needTimeline = programOptionsPtr->isJsonModeSet();
	bool writeWarningsToConsole = !(programOptionsPtr->isJsonModeSet() || programOptionsPtr->isJsonDocInfoMode());
	auto injector = di::make_injector(
		di::bind<pr::IDocumentParser>().to<pr::DocumentParser>().in(di::singleton), 
		di::bind<cp::ICompiler>().to<cp::Compiler>().in(di::singleton), 
		di::bind<cp::ISheetTemplateRenderer>().to<cp::SheetTemplateRenderer>().in(di::singleton), 
		di::bind<cp::ASheetEventRenderer>().to<cp::SheetEventRenderer>().in(di::singleton), 
		di::bind<cp::IContext>().to([&](const auto &injector) -> cp::IContextPtr
		{
			if (programOptionsPtr->isMusicXmlMode())
			{
				return injector.template create<std::shared_ptr<cp::MusicXmlContext>>();
			}
			return injector.template create<std::shared_ptr<cp::MidiContext>>();
		}),
		di::bind<cp::IPreprocessor>().to<cp::Preprocessor>().in(di::singleton), 
		di::bind<cp::ISheetNavigator>().to([&](const auto &injector) -> cp::ISheetNavigatorPtr
		{
			if (programOptionsPtr->isMusicXmlMode())
			{
				return injector.template create<std::shared_ptr<cp::MusicXmlSheetNavigator>>();
			}
			return injector.template create<std::shared_ptr<cp::SheetNavigator>>();
		}),
		di::bind<co::IConductionsPerformer>().to<co::ConductionsPerformer>().in(di::singleton), 
		di::bind<cp::IEventInformationServer>().to<cp::EventInformationServer>().in(di::singleton),
		di::bind<ICompilerProgramOptions>().to(programOptionsPtr), 
		di::bind<documentModel::Document>().to(documentPtr), 
		di::bind<compiler::IDefinitionsServer>().to<compiler::DefinitionsServer>().in(di::singleton), 
		di::bind<com::midi::Midi>().to(midiFile), 
		di::bind<app::IDocumentWriter>().to([&](const auto &injector) -> app::IDocumentWriterPtr
		{
			if (programOptionsPtr->isJsonModeSet() || programOptionsPtr->isJsonDocInfoMode() || programOptionsPtr->isJsonDebugInfoMode())
			{
				return injector.template create<std::shared_ptr<app::JsonWriter>>();
			}
			if (programOptionsPtr->isMusicXmlMode())
			{
				return injector.template create<std::shared_ptr<app::MusicXmlFileWriter>>();
			}
			return injector.template create<std::shared_ptr<app::MidiFileWriter>>();
		}),
		di::bind<cp::ICompilerVisitor>().to([&](const auto &injector) -> cp::ICompilerVisitorPtr
		{
			if (needTimeline)
			{
				return injector.template create<std::shared_ptr< cp::CompoundVisitor_N2<app::DefaultTimeline, cp::EventInformationServer> >>();
			}
			return injector.template create<std::shared_ptr<cp::EventInformationServer>>();
		}),
		di::bind<com::ILogger>().to([&](const auto &injector) -> com::ILoggerPtr
		{
			if (writeWarningsToConsole)
			{
				return injector.template create<std::shared_ptr<LoggerImpl>>();
			}
			return injector.template create<std::shared_ptr<WarningsCollectorWithConsoleLogger>>();
		}));
	FactoryConfig factory(injector);
	factory.init();
	if (programOptionsPtr->isMusicXmlMode())
	{
		auto program = injector.create<MusicXmlCompilerProgram>();
		program.prepareEnvironment();
		return program.execute();
	}
	auto program = injector.create<SheetCompilerProgram>();
	program.prepareEnvironment();
	return program.execute();
}