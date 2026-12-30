#include "api/jsonSolver.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <queue>
#include <string>
#include <unordered_map>
#include <vector>

#include <nlohmann/json.hpp>

#include "calculations/mnaSolver.h"
#include "components/switch.h"
#include "core/circuit.h"
#include "core/components.h"
#include "core/node.h"

namespace {

using json = nlohmann::json;

constexpr const char* kSchemaVersion = "1.0";

std::string toLower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

std::string toUpper(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    return s;
}

json makeErrorResponse(const std::string& code,
                       const std::string& message,
                       const std::string& analysis = "dc") {
    return json{
        {"schemaVersion", kSchemaVersion},
        {"ok", false},
        {"analysis", analysis},
        {"referenceNode", nullptr},
        {"solution", nullptr},
        {"queries", json::array()},
        {"error", {{"code", code}, {"message", message}}}
    };
}

json buildSolutionJson(const SolvedCircuit& solved) {
    json nodePotentials = json::object();
    for (const auto& [name, voltage] : solved.nodePotentials) {
        nodePotentials[name] = voltage;
    }

    json components = json::object();
    for (const auto& [name, cr] : solved.componentResults) {
        components[name] = json{
            {"type", toLower(cr.type)},
            {"node1", cr.node1},
            {"node2", cr.node2},
            {"voltageDrop", cr.voltageDrop},
            {"current", cr.current},
            {"power", cr.power}
        };
    }

    return json{
        {"nodePotentials", nodePotentials},
        {"components", components}
    };
}

std::vector<std::string> findShortestNodePath(const Circuit& circuit,
                                              const std::string& start,
                                              const std::string& end) {
    if (start == end) {
        return {start};
    }

    auto runBFS = [&](bool conductingOnly) -> std::vector<std::string> {
        std::unordered_map<std::string, std::string> parent;
        std::queue<std::string> q;
        q.push(start);
        parent[start] = "";

        while (!q.empty()) {
            std::string curr = q.front();
            q.pop();
            if (curr == end) {
                std::vector<std::string> path;
                for (std::string v = end; !v.empty(); v = parent[v]) {
                    path.push_back(v);
                }
                std::reverse(path.begin(), path.end());
                return path;
            }
            Node* nodePtr = circuit.getNode(curr);
            if (!nodePtr) {
                continue;
            }
            for (const auto& [compName, comp] : nodePtr->getConnections()) {
                if (conductingOnly && comp->getType() == "Switch") {
                    const auto* sw = static_cast<const Switch*>(comp);
                    if (sw->getState() == SwitchState::Open) {
                        continue;
                    }
                }
                Node* other = comp->getOtherNode(nodePtr);
                if (other && !parent.contains(other->getName())) {
                    parent[other->getName()] = curr;
                    q.push(other->getName());
                }
            }
        }
        return {};
    };

    std::vector<std::string> path = runBFS(true);
    if (path.empty()) {
        path = runBFS(false);
    }
    return path;
}

std::vector<Component*> findComponentsBetween(const Circuit& circuit,
                                                const std::string& u,
                                                const std::string& v) {
    std::vector<Component*> matches;
    Node* nodeU = circuit.getNode(u);
    if (!nodeU) {
        return matches;
    }
    for (const auto& [compName, comp] : nodeU->getConnections()) {
        Node* other = comp->getOtherNode(nodeU);
        if (other && other->getName() == v) {
            matches.push_back(comp);
        }
    }
    return matches;
}

json evaluateQuery(const json& q, const Circuit& circuit, const SolvedCircuit& solved) {
    if (!q.is_object() || !q.contains("type") || !q["type"].is_string()) {
        return json{{"ok", false}, {"error", {{"code", "INVALID_QUERY"}, {"message", "Each query must be an object with a string 'type'."}}}};
    }

    const std::string qtype = toLower(q["type"].get<std::string>());

    if (qtype == "summary") {
        return json{
            {"type", "summary"},
            {"ok", true},
            {"referenceNode", solved.referenceNode},
            {"solution", buildSolutionJson(solved)}
        };
    }

    if (qtype == "node_potential") {
        if (!q.contains("node") || !q["node"].is_string()) {
            return json{{"type", qtype}, {"ok", false}, {"error", {{"code", "INVALID_QUERY"}, {"message", "'node_potential' requires string field 'node'."}}}};
        }
        const std::string node = q["node"].get<std::string>();
        auto it = solved.nodePotentials.find(node);
        if (it == solved.nodePotentials.end()) {
            return json{{"type", qtype}, {"node", node}, {"ok", false}, {"error", {{"code", "NODE_NOT_FOUND"}, {"message", "Node '" + node + "' not found."}}}};
        }
        return json{{"type", qtype}, {"node", node}, {"ok", true}, {"voltage", it->second}};
    }

    if (qtype == "potential_difference") {
        if (!q.contains("node1") || !q["node1"].is_string() ||
            !q.contains("node2") || !q["node2"].is_string()) {
            return json{{"type", qtype}, {"ok", false}, {"error", {{"code", "INVALID_QUERY"}, {"message", "'potential_difference' requires string fields 'node1' and 'node2'."}}}};
        }
        const std::string n1 = q["node1"].get<std::string>();
        const std::string n2 = q["node2"].get<std::string>();
        if (!solved.nodePotentials.contains(n1) || !solved.nodePotentials.contains(n2)) {
            return json{{"type", qtype}, {"node1", n1}, {"node2", n2}, {"ok", false}, {"error", {{"code", "NODE_NOT_FOUND"}, {"message", "One or both nodes do not exist."}}}};
        }
        const double diff = solved.nodePotentials.at(n1) - solved.nodePotentials.at(n2);
        return json{
            {"type", qtype},
            {"node1", n1},
            {"node2", n2},
            {"ok", true},
            {"voltage", diff},
            {"magnitude", std::fabs(diff)}
        };
    }

    if (qtype == "component") {
        if (!q.contains("name") || !q["name"].is_string()) {
            return json{{"type", qtype}, {"ok", false}, {"error", {{"code", "INVALID_QUERY"}, {"message", "'component' requires string field 'name'."}}}};
        }
        const std::string name = q["name"].get<std::string>();
        auto it = solved.componentResults.find(name);
        if (it == solved.componentResults.end()) {
            return json{{"type", qtype}, {"name", name}, {"ok", false}, {"error", {{"code", "COMPONENT_NOT_FOUND"}, {"message", "Component '" + name + "' not found."}}}};
        }
        const ComponentResult& cr = it->second;
        return json{
            {"type", qtype},
            {"ok", true},
            {"name", cr.name},
            {"componentType", toLower(cr.type)},
            {"node1", cr.node1},
            {"node2", cr.node2},
            {"voltageDrop", cr.voltageDrop},
            {"current", cr.current},
            {"power", cr.power}
        };
    }

    if (qtype == "path") {
        if (!q.contains("nodes") || !q["nodes"].is_array() || q["nodes"].size() < 2) {
            return json{{"type", qtype}, {"ok", false}, {"error", {{"code", "INVALID_QUERY"}, {"message", "'path' requires array field 'nodes' with at least 2 node names."}}}};
        }
        std::vector<std::string> inputNodes;
        for (const auto& item : q["nodes"]) {
            if (!item.is_string()) {
                return json{{"type", qtype}, {"ok", false}, {"error", {{"code", "INVALID_QUERY"}, {"message", "All items in 'path.nodes' must be strings."}}}};
            }
            const std::string n = item.get<std::string>();
            if (!solved.nodePotentials.contains(n)) {
                return json{{"type", qtype}, {"ok", false}, {"error", {{"code", "NODE_NOT_FOUND"}, {"message", "Node '" + n + "' not found."}}}};
            }
            inputNodes.push_back(n);
        }

        std::vector<std::string> pathNodes = (inputNodes.size() == 2)
            ? findShortestNodePath(circuit, inputNodes[0], inputNodes[1])
            : inputNodes;

        if (pathNodes.empty()) {
            return json{{"type", qtype}, {"ok", false}, {"error", {{"code", "PATH_NOT_FOUND"}, {"message", "No path exists between '" + inputNodes[0] + "' and '" + inputNodes[1] + "'."}}}};
        }

        json segments = json::array();
        bool uniformCurrent = true;
        bool hasFirstCurrent = false;
        double firstCurrent = 0.0;

        for (size_t i = 0; i + 1 < pathNodes.size(); ++i) {
            const std::string& u = pathNodes[i];
            const std::string& v = pathNodes[i + 1];
            auto comps = findComponentsBetween(circuit, u, v);
            if (comps.empty()) {
                return json{{"type", qtype}, {"ok", false}, {"error", {{"code", "PATH_NOT_FOUND"}, {"message", "No direct component connects '" + u + "' and '" + v + "'."}}}};
            }

            const double stepDV = solved.nodePotentials.at(u) - solved.nodePotentials.at(v);
            double totalBranchCurrent = 0.0;
            json branchComponents = json::array();

            for (Component* c : comps) {
                const auto& cr = solved.componentResults.at(c->getName());
                const double directedI = (cr.node1 == u) ? cr.current : -cr.current;
                totalBranchCurrent += directedI;
                branchComponents.push_back(json{
                    {"name", cr.name},
                    {"type", toLower(cr.type)},
                    {"current", directedI}
                });
            }

            segments.push_back(json{
                {"from", u},
                {"to", v},
                {"voltageDrop", stepDV},
                {"totalCurrent", totalBranchCurrent},
                {"components", branchComponents}
            });

            if (!hasFirstCurrent) {
                firstCurrent = totalBranchCurrent;
                hasFirstCurrent = true;
            } else if (std::fabs(totalBranchCurrent - firstCurrent) > 1e-6) {
                uniformCurrent = false;
            }
        }

        const double totalDV = solved.nodePotentials.at(pathNodes.front()) -
                               solved.nodePotentials.at(pathNodes.back());

        json response = {
            {"type", qtype},
            {"ok", true},
            {"path", pathNodes},
            {"segments", segments},
            {"totalPotentialDifference", totalDV},
            {"uniformCurrent", hasFirstCurrent && uniformCurrent},
            {"pathCurrent", (hasFirstCurrent && uniformCurrent) ? json(firstCurrent) : json(nullptr)}
        };
        return response;
    }

    return json{
        {"type", qtype},
        {"ok", false},
        {"error", {{"code", "UNSUPPORTED_QUERY"}, {"message", "Unsupported query type '" + qtype + "'."}}}
    };
}

}  // namespace

std::string solveCircuitJson(const std::string& requestJson) {
    json req;
    try {
        req = json::parse(requestJson);
    } catch (const json::parse_error& e) {
        return makeErrorResponse("INVALID_JSON", std::string("Failed to parse JSON: ") + e.what()).dump(2);
    }

    if (!req.is_object()) {
        return makeErrorResponse("INVALID_REQUEST", "Request root must be a JSON object.").dump(2);
    }

    std::string analysisType = "dc";
    if (req.contains("analysis")) {
        if (!req["analysis"].is_object() || !req["analysis"].contains("type") || !req["analysis"]["type"].is_string()) {
            return makeErrorResponse("INVALID_REQUEST", "'analysis' must be an object with a string 'type'.").dump(2);
        }
        analysisType = toLower(req["analysis"]["type"].get<std::string>());
    }

    if (analysisType != "dc") {
        return makeErrorResponse("UNSUPPORTED_ANALYSIS",
                                 "Analysis type '" + analysisType + "' is not yet supported. Supported: 'dc'.",
                                 analysisType).dump(2);
    }

    if (!req.contains("circuit") || !req["circuit"].is_object()) {
        return makeErrorResponse("INVALID_REQUEST", "Request must contain a 'circuit' object.", analysisType).dump(2);
    }

    const json& circJson = req["circuit"];
    const std::string circuitName = (circJson.contains("name") && circJson["name"].is_string())
        ? circJson["name"].get<std::string>()
        : "unnamed";

    std::string requestedRef;
    if (circJson.contains("referenceNode") && !circJson["referenceNode"].is_null()) {
        if (!circJson["referenceNode"].is_string()) {
            return makeErrorResponse("INVALID_REQUEST", "'circuit.referenceNode' must be a string.", analysisType).dump(2);
        }
        requestedRef = circJson["referenceNode"].get<std::string>();
    }

    Circuit circuit(circuitName);

    if (circJson.contains("nodes")) {
        if (!circJson["nodes"].is_array()) {
            return makeErrorResponse("INVALID_REQUEST", "'circuit.nodes' must be an array of strings.", analysisType).dump(2);
        }
        for (const auto& nodeVal : circJson["nodes"]) {
            if (!nodeVal.is_string() || nodeVal.get<std::string>().empty()) {
                return makeErrorResponse("INVALID_REQUEST", "Each entry in 'circuit.nodes' must be a non-empty string.", analysisType).dump(2);
            }
            circuit.addNode(nodeVal.get<std::string>());
        }
    }

    if (!circJson.contains("components") || !circJson["components"].is_array()) {
        return makeErrorResponse("INVALID_REQUEST", "'circuit.components' must be an array.", analysisType).dump(2);
    }

    for (size_t i = 0; i < circJson["components"].size(); ++i) {
        const json& comp = circJson["components"][i];
        const std::string ctx = "Component[" + std::to_string(i) + "]: ";

        if (!comp.is_object()) {
            return makeErrorResponse("INVALID_COMPONENT", ctx + "must be an object.", analysisType).dump(2);
        }
        if (!comp.contains("type") || !comp["type"].is_string() ||
            !comp.contains("name") || !comp["name"].is_string() ||
            !comp.contains("node1") || !comp["node1"].is_string() ||
            !comp.contains("node2") || !comp["node2"].is_string()) {
            return makeErrorResponse("INVALID_COMPONENT", ctx + "must contain string fields 'type', 'name', 'node1', and 'node2'.", analysisType).dump(2);
        }

        const std::string type = toLower(comp["type"].get<std::string>());
        const std::string name = comp["name"].get<std::string>();
        const std::string node1 = comp["node1"].get<std::string>();
        const std::string node2 = comp["node2"].get<std::string>();

        if (name.empty() || node1.empty() || node2.empty()) {
            return makeErrorResponse("INVALID_COMPONENT", ctx + "'name', 'node1', and 'node2' must be non-empty.", analysisType).dump(2);
        }
        if (circuit.hasComponent(name)) {
            return makeErrorResponse("DUPLICATE_COMPONENT", ctx + "duplicate component name '" + name + "'.", analysisType).dump(2);
        }
        if (node1 == node2) {
            return makeErrorResponse("INVALID_COMPONENT", ctx + "'" + name + "' cannot connect a node to itself ('" + node1 + "').", analysisType).dump(2);
        }

        if (type == "resistor") {
            if (!comp.contains("value") || !comp["value"].is_number()) {
                return makeErrorResponse("INVALID_COMPONENT", ctx + "resistor '" + name + "' requires a numeric SI 'value' (ohms).", analysisType).dump(2);
            }
            const double val = comp["value"].get<double>();
            if (!std::isfinite(val) || val <= 0.0) {
                return makeErrorResponse("INVALID_COMPONENT", ctx + "resistor '" + name + "' value must be a finite positive number.", analysisType).dump(2);
            }
            circuit.addComponent("Resistor", name, node1, node2, std::to_string(val));
        } else if (type == "battery") {
            if (!comp.contains("value") || !comp["value"].is_number()) {
                return makeErrorResponse("INVALID_COMPONENT", ctx + "battery '" + name + "' requires a numeric SI 'value' (volts).", analysisType).dump(2);
            }
            const double val = comp["value"].get<double>();
            if (!std::isfinite(val)) {
                return makeErrorResponse("INVALID_COMPONENT", ctx + "battery '" + name + "' value must be a finite number.", analysisType).dump(2);
            }
            circuit.addComponent("Battery", name, node1, node2, std::to_string(val));
        } else if (type == "switch") {
            if (!comp.contains("state") || !comp["state"].is_string()) {
                return makeErrorResponse("INVALID_COMPONENT", ctx + "switch '" + name + "' requires string field 'state' ('ON' or 'OFF').", analysisType).dump(2);
            }
            const std::string state = toUpper(comp["state"].get<std::string>());
            if (state != "ON" && state != "OFF") {
                return makeErrorResponse("INVALID_COMPONENT", ctx + "switch '" + name + "' state must be 'ON' or 'OFF'.", analysisType).dump(2);
            }
            circuit.addComponent("Switch", name, node1, node2, state);
        } else {
            return makeErrorResponse("UNSUPPORTED_COMPONENT",
                                     ctx + "unsupported component type '" + type + "'. Supported: 'resistor', 'battery', 'switch'.",
                                     analysisType).dump(2);
        }
    }

    SolvedCircuit solved = MNASolver::solve(circuit, requestedRef);
    if (!solved.valid) {
        return makeErrorResponse("SOLVE_FAILED", solved.errorMessage, analysisType).dump(2);
    }

    json queryResults = json::array();
    if (req.contains("queries")) {
        if (!req["queries"].is_array()) {
            return makeErrorResponse("INVALID_REQUEST", "'queries' must be an array.", analysisType).dump(2);
        }
        for (const auto& q : req["queries"]) {
            queryResults.push_back(evaluateQuery(q, circuit, solved));
        }
    }

    json response = {
        {"schemaVersion", kSchemaVersion},
        {"ok", true},
        {"analysis", analysisType},
        {"referenceNode", solved.referenceNode},
        {"solution", buildSolutionJson(solved)},
        {"queries", queryResults},
        {"error", nullptr}
    };

    return response.dump(2);
}
