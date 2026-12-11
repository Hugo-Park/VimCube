#include "InputCommands.h"
#include "VimCubeApp.h"
#include "../io/FileManager.h"
#include <cstdint>
#include <stdexcept>
#include <vector>

namespace vimcube::interface {
    /*
        Function Name : InputCommands
        Parameters : -
        Return Type : -
        Description : Constructor for InputCommands Class
    */
    InputCommands::InputCommands()
    { }

    /*
        Function Name : InputCommands
        Parameters : std::map<int, std::string> input
        Return Type : -
        Description : Constructor for InputCommands Class
    */
    InputCommands::InputCommands(std::map<std::string, Action> input)
        : inputCommandMap(input)
    { }

    /*
        Function Name : insertItemToMap
        Parameters : std::string str, Action action
        Return Type : void
        Description : Insert a command to command map
    */
    void InputCommands::insertItemToMap(std::string str, Action action)
    {
        inputCommandMap[':' + str] = action;
    }

    /*
        Function Name : runCommand
        Parameters : std::string str
        Return Type : bool
        Description : Run input command
    */
    bool InputCommands::runCommand(std::string str)
    {
        std::stringstream ss(str);
        std::string command;
        std::vector<std::string> args;

        ss >> command;
        this->commandBuffer = command;

        std::string token;
        while (ss >> token) {
            args.push_back(token);
        }

        auto it = inputCommandMap.find(command);
        if (it != inputCommandMap.end())
        {
            it->second(args);
            return true;
        }
        return false;
    }

    std::string InputCommands::printCommandBuffer()
    {
        return this->commandBuffer;
    }

    /*
        Function Name : setPredefinedCommands
        Parameters : VimCubeApp& vimCube, std::vector<std::string>& commandHistory
        Return Type : void
        Description : Set dictonary to predefined commands. Edit this function to add new commands(dev).
    */
    void InputCommands::setPredefinedCommands(VimCubeApp& vimCube)
    {
        /*
            Syntax: q
            Description : Return to title screen
        */
        this->insertItemToMap("q", [&](const std::vector<std::string>& args) { vimCube.setActiveTab(0); vimCube.resetApp(); });

        /*
            Syntax: w <file_name>
            Description : Write File
        */
        this->insertItemToMap("w", [&](const std::vector<std::string>& args) { 
            if (!args.empty())
            {
                vimcube::file::SaveResult result = vimCube.getFileManager().writeFile(vimCube.getFileManager().getDefaultPath(), args[0], vimCube.getScene());
                vimCube.setAppMessage(result.errMsg);
                return;
            }
            vimcube::file::SaveResult result = vimCube.getFileManager().writeFile(vimCube.getFileManager().getDefaultPath(), vimCube.getFileManager().getFileName(), vimCube.getScene());
            vimCube.setAppMessage(result.errMsg);
            return;
        });

        /*
            Syntax: wq <file_name>
            Description : Write File and Quit
        */
        this->insertItemToMap("wq", [&](const std::vector<std::string>& args) { 
            if (!args.empty())
            {
                vimcube::file::SaveResult result = vimCube.getFileManager().writeFile(vimCube.getFileManager().getDefaultPath(), args[0], vimCube.getScene());
                if (!result.ok)
                {
                    vimCube.setAppMessage(result.errMsg);
                    return;
                }
                vimCube.setActiveTab(0);
                vimCube.resetApp();
                return;
            }
            vimcube::file::SaveResult result = vimCube.getFileManager().writeFile(vimCube.getFileManager().getDefaultPath(), vimCube.getFileManager().getFileName(), vimCube.getScene());

            if (!result.ok)
            {
                vimCube.setAppMessage(result.errMsg);
                return;
            }
            vimCube.setActiveTab(0);
            vimCube.resetApp();
            return;
        });

        /*
            Syntax: default <dir_path>
            Description : Set default directory
        */
        this->insertItemToMap("default", [&](const std::vector<std::string>& args) { 

            if (!args.empty()) {
                vimcube::file::SaveResult result = vimCube.getFileManager().replaceDefaultPath(args[0]);
                vimCube.setAppMessage(result.errMsg);
                return;
            }
            vimCube.setAppMessage(":default <dir_path>");
        });

        /*
            Syntax: s <id>
            Description : Select geometry by id
        */
        this->insertItemToMap("s", [&](const std::vector<std::string>& args) { 

            uint32_t id = 0;

            if (!args.empty()) {
                try {
                    id = std::stoi(args[0]);
                }

                catch (const std::invalid_argument& e) {
                    return;
                }
            }
            vimCube.selectGeo(id, true);
        });

        /*
            Syntax: ds <id>
            Description : Deselect geometry by id
        */
        this->insertItemToMap("ds", [&](const std::vector<std::string>& args) { 

            uint32_t id = 0;

            if (!args.empty()) {
                try {
                    id = std::stoi(args[0]);
                }

                catch (const std::invalid_argument& e) {
                    return;
                }
            }
            vimCube.deselectGeo(id);
        });

        /*
            Syntax: ds
            Description : Deselect selected geometry
        */
        this->insertItemToMap("ds", [&](const std::vector<std::string>& args) { 

            vimCube.deselectGeo();
        });

        /*
            Syntax: d <id>(optional)
            Description : Delete geometry by id or delete selected geometry
        */
        this->insertItemToMap("d", [&](const std::vector<std::string>& args) { 

            uint32_t id = 0;

            if (!args.empty()) {
                try {
                    id = std::stoi(args[0]);
                    auto it = std::find_if(vimCube.getScene().sceneGeos.begin(), vimCube.getScene().sceneGeos.end(), [&] (const vimcube::geometry::SceneGeometry& geo) { return geo.getId() == id; });
                    if (it == vimCube.getScene().sceneGeos.end()) return;
                    
                    vimCube.pushToUndoStack(vimCube.getScene());
                    vimCube.emptyRedoStack();
                    vimCube.removeGeoFromScene(id);
                }

                catch (const std::invalid_argument& e) {
                    return;
                }

                catch (const std::out_of_range& e) {
                    return;
                }
            }
            else
            {
                if (vimCube.getSelectedGeo() != nullptr)
                {
                    vimCube.pushToUndoStack(vimCube.getScene());
                    vimCube.emptyRedoStack();
                    vimCube.removeGeoFromScene(vimCube.getSelectedGeo()->getId());
                }
            }
        });

        /*
            Syntax: dall
            Description : Delete all geometry
        */
        this->insertItemToMap("dall", [&](const std::vector<std::string>& args) { 

            if (vimCube.getScene().sceneGeos.empty()) return;
            vimCube.pushToUndoStack(vimCube.getScene());
            vimCube.emptyRedoStack();
            vimCube.removeAllGeoFromScene();
        });

        /*
            Syntax: gr
            Description : Toggle grid indicator
        */
        this->insertItemToMap("gr", [&](const std::vector<std::string>& args) {

            if (vimCube.getHasGrid()) vimCube.setHasGrid(false);
            else vimCube.setHasGrid(true);
        });

        /*
            Syntax: ax
            Description : Toggle axis indicator
        */
        this->insertItemToMap("ax", [&](const std::vector<std::string>& args) {

            if (vimCube.getHasAxisIndicator()) vimCube.setHasAxisIndicator(false);
            else vimCube.setHasAxisIndicator(true);
        });

        /*
            Syntax: f
            Description : Toggle focus mode
        */
        this->insertItemToMap("f", [&](const std::vector<std::string>& args) {

            if (vimCube.getIsFocusMode()) vimCube.setFocusMode(false);
            else vimCube.setFocusMode(true);
        });

        this->insertItemToMap("x", [&](const std::vector<std::string>& args) {

            if (vimCube.getIsXrayMode()) vimCube.setXrayMode(false);
            else vimCube.setXrayMode(true);
        });

        /*
            Syntax: o
            Description : Reset camera position
        */
        this->insertItemToMap("o", [&](const std::vector<std::string>& args) {

            vimCube.getCamera().resetCamera();
        });

        /*
            Syntax: umax
            Description : Set undo maximum limit
        */
        this->insertItemToMap("umax", [&](const std::vector<std::string>& args) {

            uint32_t max = 0;
            if (!args.empty()) {
                try {
                    max = std::stoi(args[0]);
                }

                catch (const std::invalid_argument& e) {
                    vimCube.setAppMessage("1 ~ " + std::to_string(UNDO_MAXIMUM) + " allowed");
                    return;
                }

                catch (const std::out_of_range& e) {
                    vimCube.setAppMessage("1 ~ " + std::to_string(UNDO_MAXIMUM) + " allowed");
                    return;
                }
                vimCube.setUndoMaxLimit(max);
                vimCube.setAppMessage("Set undo maximum to " + args[0]);
            }
        });

        /*
            Syntax: b
            Description : Toggle Bank menu
        */
        this->insertItemToMap("b", [&](const std::vector<std::string>& args) {
            vimCube.setIsBankFocused(true);
            vimCube.clearSelectGeo();
        });

        /*
            Syntax: bs
            Description : Save to bank
        */
        this->insertItemToMap("bs", [&](const std::vector<std::string>& args) {

            auto geo = vimCube.getSelectedGeo();
            if (geo == nullptr)
            {
                vimCube.setAppMessage("Select geometry to save to the bank");
                return;
            }

            if (!args.empty())
            {
                try {
                    // save as nickname
                    if (!vimCube.getAppBank().insertToBank(args[0], geo->getSequenceRecord()))
                        vimCube.setAppMessage("Bank is full");
                    return;
                }

                catch (const std::invalid_argument& e) {
                    return;
                }
            }
            else if (args.empty())
            {
                // save as ID
                if (!vimCube.getAppBank().insertToBank(std::to_string(geo->getId()), geo->getSequenceRecord()))
                    vimCube.setAppMessage("Bank is full");
                return;
            }
        });

        /*
            Syntax: umax
            Description : Set undo maximum limit
        */
        this->insertItemToMap("bmax", [&](const std::vector<std::string>& args) {

            uint32_t max = 0;
            if (!args.empty()) {
                try {
                    max = std::stoi(args[0]);
                }

                catch (const std::invalid_argument& e) {
                    vimCube.setAppMessage("1 ~ " + std::to_string(vimcube::bank::BANK_MAXIMUM) + " allowed");
                    return;
                }

                catch (const std::out_of_range& e) {
                    vimCube.setAppMessage("1 ~ " + std::to_string(vimcube::bank::BANK_MAXIMUM) + " allowed");
                    return;
                }

                if (max > vimCube.getAppBank().getMaxBankLimit())
                {
                    vimCube.setAppMessage("1 ~ " + std::to_string(vimcube::bank::BANK_MAXIMUM) + " allowed");
                    return;
                }
                vimCube.getAppBank().setMaxBankLimit(max);
                vimCube.setAppMessage("Set bank maximum to " + args[0]);
            }
        });
    }

    /*
        Function Name : reset
        Parameters : -
        Return Type : void
        Description : Reset commandBuffer
    */
    void InputCommands::reset()
    {
        this->commandBuffer.clear();
    }
}
