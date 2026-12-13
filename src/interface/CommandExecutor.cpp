#include "CommandExecutor.h"
#include "../geometry/GeoFactory.h"
#include "../boolean/WorldMesh.h"
#include "../boolean/MeshCleanUp.h"
#include "../boolean/MeshBoolean.h"
#include "VimCubeApp.h"
#include <cstddef>
#include <cstdint>
#include <algorithm>
#include <optional>

namespace vimcube::command_executor {
    
    namespace {
        static constexpr float PI = 3.14159265f;

        static constexpr float RADIUS = 10.0f;
        static constexpr uint32_t RINGS = 10;
        static constexpr uint32_t SEGMENTS = 10;

        /*
            Function Name : check
            Parameters : interface::VimCubeApp& app, const std::vector<vimcube::command::Command>& cmd
            Return Type : ExecuteResult
            Description : Check pre-conditions of all commands
        */
        ExecuteResult check(interface::VimCubeApp& app, const std::vector<vimcube::command::Command>& cmd)
        {
            bool hasSelection = app.getSelectedGeo() != nullptr;
            size_t i = 0;

            for (auto& c : cmd)
            {
                switch (c.op)
                {
                case (command::Op::CreateCube):
                    if (hasSelection)
                    {
                        return ExecuteResult(false, "cannot create geometry while an object is selected", i);
                    }
                    if (c.value <= 0)
                    {
                        return ExecuteResult(false, "size must be positive value", i);
                    }
                    hasSelection = true;
                    break;

                case (command::Op::CreateSphere):
                    if (hasSelection)
                    {
                        return ExecuteResult(false, "cannot create geometry while an object is selected", i);
                    }
                    if (c.value <= 0)
                    {
                        return ExecuteResult(false, "radius must be positive value", i);
                    }
                    hasSelection = true;
                    break;

                case (command::Op::Move):
                    if (!hasSelection)
                    {
                        return ExecuteResult(false, "No selected objects", i);
                    }
                    break;

                case (command::Op::Scale):
                    if (!hasSelection)
                    {
                        return ExecuteResult(false, "No selected objects", i);
                    }
                    if (c.value == 0)
                    {
                        return ExecuteResult(false, "scale factor cannot be zero", i);
                    }
                    break;

                case (command::Op::ScaleUniform):
                    if (!hasSelection)
                    {
                        return ExecuteResult(false, "No selected objects", i);
                    }
                    if (c.value == 0)
                    {
                        return ExecuteResult(false, "scale factor cannot be zero", i);
                    }
                    break;

                case (command::Op::Rotate):
                    if (!hasSelection)
                    {
                        return ExecuteResult(false, "No selected objects", i);
                    }
                    break;

                case (command::Op::BooleanDifference):
                case (command::Op::BooleanIntersection):
                case (command::Op::BooleanUnion):
                    {
                        if (i != 0)
                        {
                            return ExecuteResult(false, "Boolean must be the first command", i);
                        }
                        if (c.operandA.isId)
                        {
                            auto itA = std::find_if(app.getScene().sceneGeos.begin(), app.getScene().sceneGeos.end(), [&](const vimcube::geometry::SceneGeometry& geo) { return geo.getId() == c.operandA.id; });
                            if (itA == app.getScene().sceneGeos.end())
                            {
                                return ExecuteResult(false, "id: " + std::to_string(c.operandA.id) + " not found", i);
                            }
                        }
                        if (c.operandB.isId)
                        {
                            auto itB = std::find_if(app.getScene().sceneGeos.begin(), app.getScene().sceneGeos.end(), [&](const vimcube::geometry::SceneGeometry& geo) { return geo.getId() == c.operandB.id; });
                            if (itB == app.getScene().sceneGeos.end())
                            {
                                return ExecuteResult(false, "id: " + std::to_string(c.operandB.id) + " not found", i);
                            }
                        }
                        if (c.operandA.isId && c.operandB.isId)
                        {
                            if (c.operandA.id == c.operandB.id)
                            {
                                return ExecuteResult(false, "Identical geometries", i);
                            }
                        }
                        hasSelection = true;
                        break;
                    }

                case (command::Op::Nothing):
                    return ExecuteResult(false, "unsupported command", i);

                case (command::Op::Delete):
                    return ExecuteResult(false, "unsupported command", i);
                }
                i++;
            }
            return ExecuteResult(true);
        }

        /*
            Function Name : computeOperandBoolean
            Parameters : const vimcube::geometry::SceneGeometry& a, const vimcube::geometry::SceneGeometry& b, const vimcube::boolean::BooleanOp& op
            Return Type : vimcube::boolean::BooleanResult
            Description : Compute boolean operand
        */
        vimcube::boolean::BooleanResult computeOperandBoolean(const vimcube::geometry::SceneGeometry& a, const vimcube::geometry::SceneGeometry& b, const vimcube::boolean::BooleanOp& op)
        {
            vimcube::boolean::BooleanResult errorResult;
            vimcube::boolean::WorldMeshResult wA = vimcube::boolean::convertToWorldMesh(a.getMesh(), a.getTransform());
            if (!wA.errorMessage.empty())
            {
                errorResult.errorMessage = wA.errorMessage;
                return errorResult;
            }

            vimcube::boolean::WorldMeshResult wB = vimcube::boolean::convertToWorldMesh(b.getMesh(), b.getTransform());
            if (!wB.errorMessage.empty())
            {
                errorResult.errorMessage = wB.errorMessage;
                return errorResult;
            }

            vimcube::boolean::CleanUpResult cA = vimcube::boolean::cleanUpMesh(wA.mesh);
            vimcube::boolean::CleanUpResult cB = vimcube::boolean::cleanUpMesh(wB.mesh);

            vimcube::boolean::BooleanResult bR = vimcube::boolean::computeMeshBoolean(cA.mesh, cB.mesh, op);
            if (!bR.errorMessage.empty())
            {
                errorResult.errorMessage = bR.errorMessage;
                return errorResult;
            }

            if (bR.mesh.getFaces().empty())
            {
                errorResult.errorMessage = "Boolean result is empty";
                return errorResult;
            }
            return bR;
        }

        struct SequenceResult
        {
            vimcube::geometry::Mesh mesh;
            vimcube::geometry::Transform transform;
            std::string record;
            std::string errorMessage;
        };

        /*
            Function Name : computeSequenceGeometry
            Parameters : const std::vector<vimcube::command::Command>& cmds
            Return Type : SequenceResult
            Description : Compute geometry with sequence
        */
        SequenceResult computeSequenceGeometry(const std::vector<vimcube::command::Command>& cmds)
        {
            SequenceResult result;
            if (cmds.empty())
            {
                result.errorMessage = "command is empty";
                return result;
            }
            if (cmds[0].op == vimcube::command::Op::CreateCube)
            {
                if (cmds[0].value <= 0)
                {
                    result.errorMessage = "value is not positive";
                    return result;
                }
                vimcube::geometry::Mesh cube = vimcube::geo_factory::createCube(cmds[0].value);
                result.mesh = std::move(cube);
            }
            else if (cmds[0].op == vimcube::command::Op::CreateSphere)
            {
                if (cmds[0].value <= 0)
                {
                    result.errorMessage = "value is not positive";
                    return result;
                }
                vimcube::geometry::Mesh sphere = vimcube::geo_factory::createSphere(cmds[0].value, RINGS, SEGMENTS);
                result.mesh = std::move(sphere);
            }
            else if (cmds[0].op == vimcube::command::Op::BooleanDifference || cmds[0].op == vimcube::command::Op::BooleanIntersection || cmds[0].op == vimcube::command::Op::BooleanUnion)
            {
                if (cmds[0].operandA.isId || cmds[0].operandB.isId)
                {
                    result.errorMessage = "not a sequence";
                    return result;
                }

                SequenceResult subResultA = computeSequenceGeometry(cmds[0].operandA.commands);
                if (!subResultA.errorMessage.empty())
                {
                    result.errorMessage = subResultA.errorMessage;
                    return result;
                }
                SequenceResult subResultB = computeSequenceGeometry(cmds[0].operandB.commands);
                if (!subResultB.errorMessage.empty())
                {
                    result.errorMessage = subResultB.errorMessage;
                    return result;
                }

                vimcube::boolean::BooleanOp opKind;
                switch (cmds[0].op)
                {
                    case (vimcube::command::Op::BooleanDifference):
                    {
                        opKind = vimcube::boolean::BooleanOp::DIFFERENCE;
                        break;
                    }
                    case (vimcube::command::Op::BooleanIntersection):
                    {
                        opKind = vimcube::boolean::BooleanOp::INTERSECTION;
                        break;
                    }
                    case (vimcube::command::Op::BooleanUnion):
                    {
                        opKind = vimcube::boolean::BooleanOp::UNION;
                        break;
                    }
                    default:
                        break;
                }
                vimcube::boolean::BooleanResult bR = computeOperandBoolean(vimcube::geometry::SceneGeometry{0, subResultA.mesh, subResultA.transform}, vimcube::geometry::SceneGeometry{0, subResultB.mesh, subResultB.transform}, opKind);
                if (!bR.errorMessage.empty())
                {
                    result.errorMessage = bR.errorMessage;
                    return result;
                }
                result.mesh = std::move(bR.mesh);
            }
            else
            {
                result.errorMessage = "invalid operation";
                return result;
            }

            for (size_t i = 1; i < cmds.size(); i++)
            {
                switch (cmds[i].op)
                {
                    case (command::Op::Move):
                    {
                        result.transform.translate(cmds[i].axis, cmds[i].value);
                        break;
                    }

                    case (command::Op::Scale):
                    {
                        if (cmds[i].value == 0)
                        {
                            result.errorMessage = "scale factor is zero";
                            return result;
                        }
                        result.transform.scale(cmds[i].axis, cmds[i].value);
                        break;
                    }

                    case (command::Op::ScaleUniform):
                    {
                        if (cmds[i].value == 0)
                        {
                            result.errorMessage = "scale factor is zero";
                            return result;
                        }
                        result.transform.scale(vimcube::math::Axis::X, cmds[i].value);
                        result.transform.scale(vimcube::math::Axis::Y, cmds[i].value);
                        result.transform.scale(vimcube::math::Axis::Z, cmds[i].value);
                        break;
                    }

                    case (command::Op::Rotate):
                    {
                        float radian = cmds[i].value * PI / 180.0f;
                        result.transform.rotate(cmds[i].axis, radian);
                        break;
                    }
                    default:
                    {
                        result.errorMessage = "invalid transform";
                        return result;
                    }
                }
            }
            return result;
        }

        /*
            Function Name : executeBoolean
            Parameters : interface::VimCubeApp& app, const vimcube::command::Command& c, const vimcube::boolean::BooleanOp& op, size_t& i
            Return Type : std::optional<ExecuteResult>
            Description : Execute boolean operation
        */
        std::optional<ExecuteResult> executeBoolean(interface::VimCubeApp& app, const vimcube::command::Command& c, const vimcube::boolean::BooleanOp& op, size_t& i)
        {
            const auto& sgeos = app.getScene().sceneGeos;
            SequenceResult rA;
            SequenceResult rB;
            if (c.operandA.isId)
            {
                auto itA = std::find_if(sgeos.begin(), sgeos.end(), [&](const vimcube::geometry::SceneGeometry& geo) { return geo.getId() == c.operandA.id; });
                const auto& a = *itA;
                rA.mesh = a.getMesh();
                rA.transform = a.getTransform();
                rA.record = a.getSequenceRecord();
            }
            else
            {
                rA = computeSequenceGeometry(c.operandA.commands);
                if (!rA.errorMessage.empty())
                {
                    return ExecuteResult(false, rA.errorMessage, i);
                }
                rA.record = c.operandA.source;
            }
            if (c.operandB.isId)
            {
                auto itB = std::find_if(sgeos.begin(), sgeos.end(), [&](const vimcube::geometry::SceneGeometry& geo) { return geo.getId() == c.operandB.id; });
                const auto& b = *itB;
                rB.mesh = b.getMesh();
                rB.transform = b.getTransform();
                rB.record = b.getSequenceRecord();
            }
            else
            {
                rB = computeSequenceGeometry(c.operandB.commands);
                if (!rB.errorMessage.empty())
                {
                    return ExecuteResult(false, rB.errorMessage, i);
                }
                rB.record = c.operandB.source;
            }
            auto computeResult = computeOperandBoolean(vimcube::geometry::SceneGeometry{0, rA.mesh, rA.transform}, vimcube::geometry::SceneGeometry{0, rB.mesh, rB.transform}, op);
            if (!computeResult.errorMessage.empty())
            {
                return ExecuteResult(false, computeResult.errorMessage, i);
            }

            std::string opKind;
            switch (op)
            {
                case (vimcube::boolean::BooleanOp::DIFFERENCE):
                {
                    opKind = "bd";
                    break;
                }
                case (vimcube::boolean::BooleanOp::INTERSECTION):
                {
                    opKind = "bi";
                    break;
                }
                case (vimcube::boolean::BooleanOp::UNION):
                {
                    opKind = "bu";
                    break;
                }
            }
            std::string newSequence = opKind + rA.record + "[" + rB.record + "]";
            if (c.operandA.isId)
                app.removeGeoFromScene(c.operandA.id);
            if (c.operandB.isId)
                app.removeGeoFromScene(c.operandB.id);
            app.selectGeo(app.addGeoToScene(computeResult.mesh), false);
            app.getSelectedGeo()->appendSequenceRecord(newSequence);
            return std::nullopt;
        }
    }

    /*
        Function Name : execute
        Parameters : interface::VimCubeApp& app, const std::vector<vimcube::command::Command>& cmd
        Return Type : ExecuteResult
        Description : Excute commands
    */
    ExecuteResult execute(interface::VimCubeApp& app, const std::vector<vimcube::command::Command>& cmd)
    {
        ExecuteResult result = check(app, cmd);
        if(!result.ok)
            return result;

        size_t i = 0;
        for (auto& c : cmd)
        {
            switch (c.op)
            {
                case (command::Op::CreateCube):
                {
                    vimcube::geometry::Mesh cube = vimcube::geo_factory::createCube(c.value);
                    app.selectGeo(app.addGeoToScene(cube), false);
                    break;
                }

                case (command::Op::CreateSphere):
                {
                    vimcube::geometry::Mesh sphere = vimcube::geo_factory::createSphere(c.value, RINGS, SEGMENTS);
                    app.selectGeo(app.addGeoToScene(sphere), false);
                    break;
                }

                case (command::Op::Move):
                {
                    vimcube::geometry::SceneGeometry* selectedGeo = app.getSelectedGeo();
                    selectedGeo->getTransform().translate(c.axis, c.value);
                    break;
                }

                case (command::Op::Scale):
                {
                    vimcube::geometry::SceneGeometry* selectedGeo = app.getSelectedGeo();
                    selectedGeo->getTransform().scale(c.axis, c.value);
                    break;
                }

                case (command::Op::ScaleUniform):
                {
                    vimcube::geometry::SceneGeometry* selectedGeo = app.getSelectedGeo();
                    selectedGeo->getTransform().scale(vimcube::math::Axis::X, c.value);
                    selectedGeo->getTransform().scale(vimcube::math::Axis::Y, c.value);
                    selectedGeo->getTransform().scale(vimcube::math::Axis::Z, c.value);
                    break;
                }

                case (command::Op::Rotate):
                {
                    vimcube::geometry::SceneGeometry* selectedGeo = app.getSelectedGeo();
                    float radian = c.value * PI / 180.0f;
                    selectedGeo->getTransform().rotate(c.axis, radian);
                    break;
                }

                case (command::Op::BooleanDifference):
                {
                    std::optional<ExecuteResult> r = executeBoolean(app, c, vimcube::boolean::BooleanOp::DIFFERENCE, i);
                    if (r != std::nullopt)
                    {
                        return *r;
                    }
                    break;
                }

                case (command::Op::BooleanIntersection):
                {
                    std::optional<ExecuteResult> r = executeBoolean(app, c, vimcube::boolean::BooleanOp::INTERSECTION, i);
                    if (r != std::nullopt)
                    {
                        return *r;
                    }
                    break;
                }

                case (command::Op::BooleanUnion):
                {
                    std::optional<ExecuteResult> r = executeBoolean(app, c, vimcube::boolean::BooleanOp::UNION, i);
                    if (r != std::nullopt)
                    {
                        return *r;
                    }
                    break;
                }

                case (command::Op::Nothing):
                    break;

                case (command::Op::Delete):
                    break;
            }
            i++;
        }
        return ExecuteResult(true);
    }
}
