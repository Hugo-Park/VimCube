#ifndef COMMAND_PARSER_H
#define COMMAND_PARSER_H

#include <vector>
#include <string>
#include "Command.h"
namespace vimcube::command {

    struct ParseResult
    {
        bool ok = false;
        std::vector<vimcube::command::Command> commands;            // Parsed commands
        std::string errorMsg;                                       // Error message
        size_t errorPos = 0;                                        // Position of error string
        std::vector<vimcube::command::Command> partialCommands;     // Part of commands
        bool incomplete = false;                                    // Check if incomplete

        ParseResult() = default;
        ParseResult(bool ok, std::vector<vimcube::command::Command> cmds, std::string errMsg, size_t errPos) : ok(ok), commands(cmds), errorMsg(errMsg), errorPos(errPos) {}
        ParseResult(bool ok, std::string erMsg, size_t erPos) : ok(ok), errorMsg(erMsg), errorPos(erPos) {} // Constructor for an error object
    };

    ParseResult parse(const std::string& input);
    std::string getAppendRecord(const std::string& input);

    VerbType classifyVerbStart(const char c);
    bool getIsAxisNeeded(const vimcube::command::Op op);
    bool getIsValueNeeded(const vimcube::command::Op op);
}

#endif
