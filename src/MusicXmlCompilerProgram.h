#pragma once

#include <parser/IDocumentParser.h>
#include <com/common.hpp>
#include <forward.hpp>
#include "ICompilerProgramOptions.h"
#include <compiler/ICompiler.h>
#include <compiler/IPreprocessor.h>
#include <conductor/IConductionsPerformer.h>
#include <com/ILogger.h>
#include <ostream>
#include <app/IDocumentWriter.h>

class MusicXmlCompilerProgram
{
protected:
    ICompilerProgramOptionsPtr _programOptions;
    com::ILoggerPtr _logger;
    parser::IDocumentParserPtr _documentParser;
    compiler::ICompilerPtr _compiler;
    compiler::IContextPtr _context;
    compiler::IPreprocessorPtr _preprocessor;
    app::IDocumentWriterPtr _documentWriter;

public:
    MusicXmlCompilerProgram(
        ICompilerProgramOptionsPtr programOptions,
        com::ILoggerPtr logger,
        parser::IDocumentParserPtr documentParser,
        compiler::ICompilerPtr compiler,
        compiler::IContextPtr context,
        compiler::IPreprocessorPtr preprocessor,
        app::IDocumentWriterPtr documentWriter) : _programOptions(programOptions),
                                                                                   _logger(logger),
                                                                                   _documentParser(documentParser),
                                                                                   _compiler(compiler),
                                                                                   _context(context),
                                                                                   _preprocessor(preprocessor),
                                                                                   _documentWriter(documentWriter)
    {
    }
    virtual int execute();
    virtual void prepareEnvironment();
    virtual ~MusicXmlCompilerProgram() = default;

protected:
    virtual void prepareContext();
    virtual void printIntro(std::ostream &os);
    virtual void prepareSearchPaths();
    virtual void addSearchPath(const com::String &path);
    virtual void printSearchPaths() const;
    virtual void compile();

private:
    com::Path prepareJSONInput(const std::string &base64JsonInputStr);
};
