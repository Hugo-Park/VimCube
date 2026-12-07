#include "SequenceRunner.h"
#include "VimCubeApp.h"
#include <string>
#include "../command/CommandParser.h"
#include "CommandExecutor.h"

namespace vimcube::interface {

    /*
        Function Name : runSequence
        Parameters : VimCubeApp& app, const std::string& input
        Return Type : RunnerResult
        Description : Make RunnerResult object by using error messages and error positions
    */
    RunnerResult runSequence(VimCubeApp& app, const std::string& input)
    {
        vimcube::command::ParseResult parseResult = vimcube::command::parse(input);
        if (!parseResult.ok)
        {
            std::string errMsg = "[Parse Error] " + parseResult.errorMsg + " at " + std::to_string(parseResult.errorPos);
            return RunnerResult(false, errMsg);
        }

        vimcube::command_executor::ExecuteResult exeResult = vimcube::command_executor::execute(app, parseResult.commands, true);
        if (!exeResult.ok)
        {
            std::string errMsg = "[Execute Error] " + exeResult.errorMsg + " at " + std::to_string(exeResult.errorIndex);
            return RunnerResult(false, errMsg);
        }

        return RunnerResult(true);
    }
    
    /*
        Function Name : previewSequence
        Parameters : VimCubeApp& app, const std::string& input
        Return Type : RunnerResult
        Description : Make preview of RunnerResult object
    */
    RunnerResult previewSequence(VimCubeApp& app, const std::string& input)
    {
        RunnerResult result;
        app.restoreSnapshot();
        vimcube::command::ParseResult parseResult = vimcube::command::parse(input);
        vimcube::command_executor::ExecuteResult exeResult;
        
        if(parseResult.ok)
        {
            exeResult = vimcube::command_executor::execute(app, parseResult.commands);
            if (!exeResult.ok)
            {
                result.errorMsg = exeResult.errorMsg;
            }
            else
            {
                result.ok = true;
            }
            return result;
        }
        else
        {
            exeResult = vimcube::command_executor::execute(app, parseResult.partialCommands);
            if (!exeResult.ok)
            {
                result.errorMsg = exeResult.errorMsg;
            }
            else
            {
                result.errorMsg = parseResult.errorMsg;
                result.incomplete = parseResult.incomplete;
            }
            return result;
        }
    }
}
