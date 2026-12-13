#pragma once

#include "ADocumentWriter.h"
#include <forward.hpp>
#include <ICompilerProgramOptions.h>
#include <com/ILogger.h>
#include <compiler/context/MusicXmlContext.h>

namespace app
{
    class MusicXmlFileWriter : public ADocumentWriter
    {
    private:
        ICompilerProgramOptionsPtr _programOptions;
        compiler::MusicXmlContextPtr _context;
        com::ILoggerPtr _logger;

    public:
        MusicXmlFileWriter(
            ICompilerProgramOptionsPtr programOptions,
            compiler::MusicXmlContextPtr context,
            com::ILoggerPtr logger)
            : ADocumentWriter(logger),
              _programOptions(programOptions),
              _context(context),
              _logger(logger)
        {
        }
        virtual void write(documentModel::DocumentPtr document) override;
        virtual ~MusicXmlFileWriter() = default;
    };
}
