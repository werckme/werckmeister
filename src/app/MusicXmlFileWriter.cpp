#include "MusicXmlFileWriter.h"
#include <compiler/MusicXmlRenderer.h>
#include <boost/filesystem.hpp>
#include <fstream>
#include <iostream>

namespace app
{
    void MusicXmlFileWriter::write(documentModel::DocumentPtr)
    {
        if (_programOptions->isNoFileSet())
        {
            compiler::renderMusicXml(*_context, std::cout);
            std::cout.flush();
            return;
        }
        std::string outfile = "unnamed.xml";
        if (_programOptions->isOutputSet())
        {
            outfile = _programOptions->getOutput();
        }
        else if (_programOptions->isInputSet())
        {
            outfile = boost::filesystem::path(_programOptions->getInput()).filename().string() + ".xml";
        }
        std::ofstream fstream(outfile.c_str(), std::ios::binary);
        if (!fstream)
        {
            throw std::runtime_error("failed to open output file: " + outfile);
        }
        compiler::renderMusicXml(*_context, fstream);
        fstream.flush();
        _logger->babble(WMLogLambda(log << "wrote " << outfile));
    }
}
