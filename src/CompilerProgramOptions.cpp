#include "CompilerProgramOptions.h"
#include <stdexcept>

#define ARG_HELP "help"
#define ARG_INPUT "input"
#define ARG_OUTPUT "output"
#define ARG_MODE "mode"
#define ARG_NOMETA "nometa"
#define ARG_VERSION "version"
#define ARG_VERBOSE "verbose"
#define ARG_DEBUG "debug"
#define ARG_BEGIN "begin"
#define ARG_END "end"
#define ARG_NOFILE "nofile"

namespace
{
   const char* modeHelpText =  "mode: normal | musicXml | json | validate | debugSymbols. In JSON mode the input and output will be implemented using JSON strings. The input JSON has to be Base64 encoded. \n\tValidate mode checks for errors and returns the validation result as json object.";
}

void CompilerProgramOptions::parseProgrammArgs(size_t argc, const char **argv)
{
    namespace po = boost::program_options;
    optionsDescription.add_options()
    (ARG_HELP, "produce help message")
    (ARG_INPUT, po::value<std::string>(), "input file")
    (ARG_OUTPUT, po::value<std::string>(), "output file")
    (ARG_MODE, po::value<std::string>(), modeHelpText)
    (ARG_NOMETA, "dosen't render midi meta events like track name or tempo")
    (ARG_NOFILE, "musicXml mode only: writes the result to the console instead of a file")
    (ARG_VERSION, "prints the werckmeister version")
    (ARG_VERBOSE, "prints further informations to the output")
    (ARG_DEBUG, "prints debug informations to the output")
    (ARG_BEGIN, po::value<double>(), "start postition in quarter notes. E.g.: 1.2")
    (ARG_END, po::value<double>(), "end postition in quarter notes. E.g.: 1.2");
    po::positional_options_description p;
    p.add(ARG_INPUT, -1);
    po::store(po::command_line_parser((int)argc, argv).options(optionsDescription).positional(p).run(), variables);
    po::notify(variables);
    if (isNoFileSet() && !isMusicXmlMode())
    {
        throw std::runtime_error("--" ARG_NOFILE " is only supported in musicXml mode");
    }
    if (isNoFileSet() && isOutputSet())
    {
        throw std::runtime_error("--" ARG_NOFILE " can not be combined with --" ARG_OUTPUT);
    }
}

void CompilerProgramOptions::printHelpText(std::ostream &os)
{
    os << optionsDescription;
}

bool CompilerProgramOptions::isVerboseSet() const
{
    return !!variables.count(ARG_VERBOSE);
}

bool CompilerProgramOptions::isDebugSet() const
{
    return !!variables.count(ARG_DEBUG);
}

bool CompilerProgramOptions::isHelpSet() const
{
    return !!variables.count(ARG_HELP);
}

bool CompilerProgramOptions::isInputSet() const
{
    return !!variables.count(ARG_INPUT);
}

com::String CompilerProgramOptions::getInput() const
{
    return variables[ARG_INPUT].as<std::string>();
}

bool CompilerProgramOptions::isOutputSet() const
{
    return !!variables.count(ARG_OUTPUT);
}

bool CompilerProgramOptions::isNoMetaSet() const
{
    return !!variables.count(ARG_NOMETA);
}

bool CompilerProgramOptions::isNoFileSet() const
{
    return !!variables.count(ARG_NOFILE);
}

com::String CompilerProgramOptions::getOutput() const
{
    return variables[ARG_OUTPUT].as<std::string>();
}

bool CompilerProgramOptions::isJsonModeSet() const
{
    if (variables.count(ARG_MODE) == 0)
    {
        return false;
    }
    return variables[ARG_MODE].as<std::string>() == "json";
}

bool CompilerProgramOptions::isMusicXmlMode() const
{
    if (variables.count(ARG_MODE) == 0)
    {
        return false;
    }
    return variables[ARG_MODE].as<std::string>() == "musicXml";
  
}


bool CompilerProgramOptions::isJsonDocInfoMode() const
{
    if (variables.count(ARG_MODE) == 0)
    {
        return false;
    }
    return variables[ARG_MODE].as<std::string>() == "validate";
}

bool CompilerProgramOptions::isJsonDebugInfoMode() const 
{
    if (variables.count(ARG_MODE) == 0)
    {
        return false;
    }
    return variables[ARG_MODE].as<std::string>() == "debugSymbols";
}

bool CompilerProgramOptions::isVersionSet() const
{
    return !!variables.count(ARG_VERSION);
}

bool CompilerProgramOptions::isBeginSet() const
{
    return !!variables.count(ARG_BEGIN);
}

bool CompilerProgramOptions::isEndSet() const
{
    return !!variables.count(ARG_END);
}

double CompilerProgramOptions::getBegin() const
{
    return variables[ARG_BEGIN].as<double>();
}

double CompilerProgramOptions::getEnd() const
{
    return variables[ARG_END].as<double>();
}
