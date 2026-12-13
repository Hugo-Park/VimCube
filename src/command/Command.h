#ifndef COMMAND_H
#define COMMAND_H

#include <cstdint>
#include <vector>
#include "../utility/Math.h"

namespace vimcube::command {

    enum class Op { Nothing, CreateCube, CreateSphere, Move, Scale, ScaleUniform, Rotate, Delete, BooleanDifference, BooleanIntersection, BooleanUnion };
    enum class VerbType { NONE, CREATE, EDIT, BOOLEAN };

    struct Command;
    struct Operand
    {
        bool isId = false;
        uint32_t id = 0;
        std::vector<Command> commands;
        std::string source;
    };

    struct Command
    {
        Op op = Op::Nothing;
        vimcube::math::Axis axis = vimcube::math::Axis::X;
        float value = 0.0f;
        Operand operandA;
        Operand operandB;
        size_t endPos = 0;
    };

}
#endif
