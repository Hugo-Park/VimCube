#include "CommandParser.h"
#include "Command.h"
#include <algorithm>
#include <array>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>

namespace vimcube::command {

    namespace
    {
        struct Verb
        {
            std::string_view name;
            Op op;
            bool needsValue = false;
            bool needsAxis = false;
        };

        const std::array verbTable = { 

            Verb{ "c", Op::CreateCube, 1, 0 },
            Verb{ "p", Op::CreateSphere, 1, 0 },
            Verb{ "m", Op::Move, 1, 1 },
            Verb{ "ww", Op::ScaleUniform, 1, 0 },
            Verb{ "w", Op::Scale, 1, 1 },
            Verb{ "r", Op::Rotate, 1, 1 }
            
        };

        /*
            Function Name : findVerb
            Parameters : const std::string& input, size_t pos
            Return Type : const Verb*
            Description : Find verb in the given input statements
        */
        const Verb* findVerb(const std::string& input, size_t pos)
        {
            const Verb* bestCand = nullptr;
            for (const auto& v : vimcube::command::verbTable)
            {
                if ((input.compare(pos, v.name.size(), v.name) == 0))
                {
                    if (bestCand == nullptr || v.name.length() > bestCand->name.length())
                    {
                        bestCand = &v;
                    }
                }
            }
            return bestCand;
        }

        /*
            Function Name : readNumber
            Parameters : const std::string& input, size_t& pos, float& out
            Return Type : bool
            Description : Read number following by verb
        */
        bool readNumber(const std::string& input, size_t& pos, float& out)
        {
            size_t i = pos;
            size_t start = pos;

            size_t digitsBefore = 0;
            if (i < input.size())
            {
                // Read plus/minus
                if (input[i] == '-' || input[i] == '+')
                    i++;

                // Read integer part
                while (i < input.size() && input[i] >= '0' && input[i] <= '9')
                {
                    i++;
                    digitsBefore++;
                }
            }

            // Read float part
            size_t digitsAfter = 0;
            if (i < input.size() && input[i] == '.')
            {
                i++;
                while (i < input.size() && input[i] >= '0' && input[i] <= '9')
                {
                    i++;
                    digitsAfter++;
                }
            }
            
            if (digitsBefore + digitsAfter == 0) return false;

            // End parsing
            try
            {
                out = std::stof(input.substr(start, i - start));
                pos = i;
                return true;
            }
            catch (const std::out_of_range& e)
            {
                return false;
            }
        }

        /*
            Function Name : readAxis
            Parameters : char c, vimcube::math::Axis& axis
            Return Type : bool
            Description : Read axis following by number
        */
        bool readAxis(char c, vimcube::math::Axis& axis)
        {
            if (c == 'x')
            {
                axis = vimcube::math::Axis::X;
                return true;
            }
            else if (c == 'y')
            {
                axis = vimcube::math::Axis::Y;
                return true;
            }
            else if (c == 'z')
            {
                axis = vimcube::math::Axis::Z;
                return true;
            }
            return false;
        }

        /* Define error types */
        enum class ErrorType { UNKNOWN_VERB, NUMBER_EXPECTED, AXIS_EXPECTED, BOOLEAN_SYNTAX };

        /*
            Function Name : makeError
            Parameters : ParseResult& result, const std::string& input, ErrorType err, const std::string& errorMsg, size_t pos
            Return Type : ParseResult
            Description : Make an error object
        */
        ParseResult makeError(ParseResult& result, const std::string& input, ErrorType err, const std::string& errorMsg, size_t pos)
        {
            ParseResult returnResult(false, errorMsg, pos);
            returnResult.partialCommands = std::move(result.commands);

            // Check imcomplete
            if (err == ErrorType::UNKNOWN_VERB)
                returnResult.incomplete = false;
            else if (err == ErrorType::NUMBER_EXPECTED)
            {
                bool isIncomplete = true;
                for (size_t i = pos; i < input.size(); i++)
                {
                    if (input[i] != '+' && input[i] != '-' && input[i] != '.' && input[i] != ' ')
                    {
                        returnResult.incomplete = false;
                        isIncomplete = false;
                        break;
                    }
                }
                if (isIncomplete)
                    returnResult.incomplete = true;
            }

            else if (err == ErrorType::AXIS_EXPECTED)
            {
                if (pos == input.size())
                    returnResult.incomplete = true;
            }

            else if (err == ErrorType::BOOLEAN_SYNTAX)
            {
                if (pos == input.size())
                    returnResult.incomplete = true;
            }

            return returnResult;
        }

        bool parseStatements(const std::string& input, size_t& pos, char stopChar, ParseResult& out);
        bool parseBoolean(const std::string& input, size_t& pos, ParseResult& out)
        {
            pos++;
            if (pos >= input.size())
            {
                out = makeError(out, input, ErrorType::BOOLEAN_SYNTAX, "kind(d/i/u) expected", pos);
                return true;
            }

            Command cmd;
            if (input[pos] == 'd')
            {
                cmd.op = Op::BooleanDifference;
                pos++;
            }
            else if (input[pos] == 'i')
            {
                cmd.op = Op::BooleanIntersection;
                pos++;
            }
            else if (input[pos] == 'u')
            {
                cmd.op = Op::BooleanUnion;
                pos++;
            }
            else
            {
                out = makeError(out, input, ErrorType::BOOLEAN_SYNTAX, "kind(d/i/u) expected", pos);
                return true;
            }

            // read operandA
            if (pos >= input.size())
            {
                out = makeError(out, input, ErrorType::BOOLEAN_SYNTAX, "operand expected", pos);
                return true;
            }
            else if (input[pos] >= '0' && input[pos] <= '9')
            {
                // parse Id
                std::string num;
                while (input[pos] >= '0' && input[pos] <= '9')
                {
                    num += input[pos];
                    pos++;
                }
                cmd.operandA.isId = true;
                try
                {
                    unsigned long value = std::stoul(num);
                    if (value > std::numeric_limits<uint32_t>::max())
                    {
                        out = makeError(out, input, ErrorType::BOOLEAN_SYNTAX, "id is out of range", pos);
                        return true;
                    }
                    cmd.operandA.id = static_cast<uint32_t>(value);
                }
                catch (const std::out_of_range& e)
                {
                    out = makeError(out, input, ErrorType::BOOLEAN_SYNTAX, "id is out of range", pos);
                    return true;
                }
            }
            else
            {
                ParseResult sub;
                size_t tempPos = pos;
                if(parseStatements(input, pos, '[', sub))
                {
                    ParseResult e(false, sub.errorMsg, sub.errorPos);
                    e.incomplete = sub.incomplete;
                    e.partialCommands = std::move(out.commands);
                    out = std::move(e);
                    return true;
                }
                if (sub.commands.empty())
                {
                    out = makeError(out, input, ErrorType::BOOLEAN_SYNTAX, "operand expected", pos);
                    return true;
                }
                cmd.operandA.commands = std::move(sub.commands);
                cmd.operandA.source = input.substr(tempPos, pos - tempPos);
                cmd.operandA.isId = false;
            }

            // parse bracket '['
            if (pos >= input.size())
            {
                out = makeError(out, input, ErrorType::BOOLEAN_SYNTAX, "'[' expected", pos);
                return true;
            }
            if (input[pos] == '[')
            {
                pos++;
            }
            else
            {
                out = makeError(out, input, ErrorType::BOOLEAN_SYNTAX, "'[' expected", pos);
                return true;
            }

            // read operandB
            if (pos >= input.size())
            {
                out = makeError(out, input, ErrorType::BOOLEAN_SYNTAX, "operand expected", pos);
                return true;
            }
            else if (input[pos] >= '0' && input[pos] <= '9')
            {
                // parse Id
                std::string num;
                while (input[pos] >= '0' && input[pos] <= '9')
                {
                    num += input[pos];
                    pos++;
                }
                cmd.operandB.isId = true;
                try
                {
                    unsigned long value = std::stoul(num);
                    if (value > std::numeric_limits<uint32_t>::max())
                    {
                        out = makeError(out, input, ErrorType::BOOLEAN_SYNTAX, "id is out of range", pos);
                        return true;
                    }
                    cmd.operandB.id = static_cast<uint32_t>(value);
                }
                catch (const std::out_of_range& e)
                {
                    out = makeError(out, input, ErrorType::BOOLEAN_SYNTAX, "id is out of range", pos);
                    return true;
                }
            }
            else
            {
                ParseResult sub;
                size_t tempPos = pos;
                if(parseStatements(input, pos, ']', sub))
                {
                    ParseResult e(false, sub.errorMsg, sub.errorPos);
                    e.incomplete = sub.incomplete;
                    e.partialCommands = std::move(out.commands);
                    out = std::move(e);
                    return true;
                }
                if (sub.commands.empty())
                {
                    out = makeError(out, input, ErrorType::BOOLEAN_SYNTAX, "operand expected", pos);
                    return true;
                }
                cmd.operandB.commands = std::move(sub.commands);
                cmd.operandB.source = input.substr(tempPos, pos - tempPos);
                cmd.operandB.isId = false;
            }

            // parse bracket ']'
            if (pos >= input.size())
            {
                out = makeError(out, input, ErrorType::BOOLEAN_SYNTAX, "']' expected", pos);
                return true;
            }
            if (input[pos] == ']')
            {
                pos++;
            }
            else
            {
                out = makeError(out, input, ErrorType::BOOLEAN_SYNTAX, "']' expected", pos);
                return true;
            }

            cmd.endPos = pos;
            out.commands.push_back(std::move(cmd));
            return false;
        }

        bool parseStatements(const std::string& input, size_t& pos, char stopChar, ParseResult& out)
        {
            while (pos < input.size() && input[pos] != stopChar)
            {
                if (input[pos] == 'b')
                {
                    if(parseBoolean(input, pos, out))
                        return true;
                }
                else
                {
                    const Verb* v = findVerb(input, pos);
                    if (v == nullptr)
                    {
                        out = makeError(out, input, ErrorType::UNKNOWN_VERB, "unknown verb", pos);
                        return true;
                    }

                    Command cmd;
                    cmd.op = v->op;

                    pos += v->name.size();

                    if (v->needsValue)
                    {
                        if(!readNumber(input, pos, cmd.value))
                        {
                            out = makeError(out, input, ErrorType::NUMBER_EXPECTED, "number expected", pos);
                            return true;
                        }
                    }

                    if (v->needsAxis)
                    {
                        if (!readAxis(input[pos], cmd.axis))
                        {
                            out = makeError(out, input, ErrorType::AXIS_EXPECTED, "axis(x/y/z) expected", pos);
                            return true;
                        }
                        pos++;
                    }
                    out.commands.push_back(cmd);
                }
            }

            if (stopChar != '\0' && pos >= input.size())
            {
                return false;
            }
            return false;
        }
    }

    /*
        Function Name : parse
        Parameters : const std::string& input
        Return Type : ParseResult
        Description : Parse the given keybinding input
    */
    ParseResult parse(const std::string& input)
    {
        ParseResult result;
        size_t pos = 0;

        if(parseStatements(input, pos, '\0', result))
        {
            return result;
        }

        result.ok = true;
        return result;
    }

    /*
        Function Name : getAppendRecord
        Parameters : const std::string& input
        Return Type : std::string
        Description : Return sequence record to append safely
    */
    std::string getAppendRecord(const std::string& input)
    {
        ParseResult r = parse(input);
        if (!r.commands.empty())
        {
            if (r.commands[0].op == Op::BooleanDifference || r.commands[0].op == Op::BooleanIntersection || r.commands[0].op == Op::BooleanUnion)
            {
                return input.substr(r.commands[0].endPos);
            }
        }
        return input;
    }

    /*
        Function Name : classifyVerbStart
        Parameters : const char c
        Return Type : VerbType
        Description : Classify the first character of Verb
    */
    VerbType classifyVerbStart(const char c)
    {
        if (c == 'b')
        {
            return VerbType::BOOLEAN;
        }
        auto it = std::find_if(verbTable.begin(), verbTable.end(), [c](const Verb& v){ return c == v.name[0];});
        if (it == verbTable.end())
            return VerbType::NONE;

        switch (it->op)
        {
            case (Op::CreateCube):
            case (Op::CreateSphere):
                return VerbType::CREATE;

            case (Op::Move):
            case (Op::Scale):
            case (Op::ScaleUniform):
            case (Op::Rotate):
            case (Op::Delete):
                return VerbType::EDIT;
            case (Op::BooleanDifference):
            case (Op::BooleanIntersection):
            case (Op::BooleanUnion):
                return VerbType::BOOLEAN;

            case (Op::Nothing):
                return VerbType::NONE;
        }
        return VerbType::NONE;
    }

    /*
        Function Name : getIsAxisNeeded
        Parameters : const vimcube::command::Op op
        Return Type : bool
        Description : Check if axis needed
    */
    bool getIsAxisNeeded(const vimcube::command::Op op)
    {
        auto it = std::find_if(verbTable.begin(), verbTable.end(), [op](const Verb& v){ return v.op == op; });
        if (it != verbTable.end())
        {
            return it->needsAxis;
        }
        return false;
    }

    /*
        Function Name : getIsValueNeeded
        Parameters : const vimcube::command::Op op
        Return Type : bool
        Description : Check if value needed
    */
    bool getIsValueNeeded(const vimcube::command::Op op)
    {
        auto it = std::find_if(verbTable.begin(), verbTable.end(), [op](const Verb& v){ return v.op == op; });
        if (it != verbTable.end())
        {
            return it->needsValue;
        }
        return false;
    }
}
