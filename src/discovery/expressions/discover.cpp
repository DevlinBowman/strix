// Attribute each field requirement to the binding that needs it. Follow an
// argument through helpers without specializing their open parameters.
#include "standard/library.hpp"
#include "discovery/expressions/discover.hpp"
#include "language/values.hpp"

#include <queue>
#include <set>
#include <tuple>

namespace strix::expression {

namespace {

struct Uses {
    const Function& owner;
    const Functions& functions;
    const Catalog& catalog;
    Symbols& symbols;
    std::set<std::tuple<std::size_t, std::string, std::string, std::string>> seen;

    void field(const Node& site, const std::string& type, const Function& body, const Node& read) {
        if (type.empty() || primitive(type) || !symbols.find(type)) return;

        const auto& base = body.nodes[read.inputs.front()];
        const bool fixed = base.kind == Kind::reference || base.kind == Kind::instance ||
                           base.kind == Kind::parent;
        const auto reference = fixed || base.kind == Kind::field ? body.fieldPath(read) : std::string{};
        const auto& path = reference.empty() ? read.text : reference;
        if (!seen.emplace(site.at.line, type, path, read.type).second) return;

        const auto contract = catalog.read(type, read.text, read.type, base.mayBeLive());
        // A typed helper owns its dependency. An open helper can only
        // discover this property at a call site that supplies the model.
        if (contract.derived && (&body == &owner || base.type.empty())) {
            symbols.propertyRead(read.text, {owner.name, site.site, body.fieldPath(read), site.at});
        }

        const auto evidence = read.refined ? Evidence::satisfied : contract.evidence;
        symbols.expect(type, {owner.name, site.site, read.text, read.type, site.at, evidence, reference});
        if (evidence != Evidence::missing && evidence != Evidence::incompatible) return;
        if (symbols.find(owner.name)->issue) return;

        const auto reason = evidence == Evidence::missing ? "missing" : "incompatible";
        const auto expected = library::annotation(read.type);
        symbols.block(owner.name, "needs " + type + "." + read.text + " : " + expected +
                                  " [" + reason + "]", site.at, site.site,
                                  evidence == Evidence::missing ? "MissingRequirement" : "IncompatibleType");
    }

    // Follow the caller's model through open helpers, advancing the model
    // after each known field without specializing the shared function.
    void argument(const Node& site, const std::string& type, const Function& callee, Slot input) {
        if (type.empty() || primitive(type)) return;

        using Input = std::tuple<const Function*, Slot, std::string>;
        std::queue<Input> pending;
        std::set<Input> visited;
        pending.emplace(&callee, input, type);

        while (!pending.empty()) {
            const auto [body, slot, model] = pending.front();
            pending.pop();
            if (!visited.emplace(body, slot, model).second) continue;

            for (Slot index = 0; index < body->nodes.size(); ++index) {
                const auto& node = body->nodes[index];
                for (std::size_t i = 0; i < node.inputs.size(); ++i) {
                    if (node.inputs[i] != slot) continue;

                    if (node.kind == Kind::field) {
                        field(site, model, *body, node);
                        const auto next = node.refined ? node.type : catalog.read(model, node.text).type;
                        if (!next.empty() && !primitive(next)) pending.emplace(body, index, next);
                    } else if (node.kind == Kind::local || (node.kind == Kind::choice && i > 0)) {
                        pending.emplace(body, index, model);
                    } else if (node.kind == Kind::call) {
                        const auto next = functions.find(body->callName(node));
                        if (next == functions.end() || i >= next->second.parameters.size()) continue;
                        pending.emplace(&next->second, next->second.parameters[i].slot, model);
                    }
                }
            }
        }
    }

    void call(const Node& node) {
        const auto& name = owner.callName(node);
        const auto found = functions.find(name);
        if (found != functions.end()) {
            const auto& callee = found->second;
            if (node.inputs.size() != callee.parameters.size()) return;

            for (std::size_t i = 0; i < node.inputs.size(); ++i) {
                const auto& type = owner.nodes[node.inputs[i]].type;
                argument(node, type, callee, callee.parameters[i].slot);
            }
            return;
        }

        if (node.callee || symbols.find(name)->defined()) {
            symbols.block(owner.name, node.text + " is not a function", node.at, node.site, "InvalidOperand");
            return;
        }

        for (std::size_t i = 0; i < node.inputs.size(); ++i) {
            const auto& type = owner.nodes[node.inputs[i]].type;
            const auto label = "input " + std::to_string(i + 1);
            symbols.expect(node.text, {owner.name, node.site, label, type, node.at, Evidence::pending});
        }
        symbols.expect(node.text, {owner.name, node.site, "->", node.type, node.at, Evidence::pending});
    }
};

} // namespace

void discover(Functions& bodies, const Functions& functions, const Catalog& catalog, Symbols& symbols) {
    for (auto& [name, body] : bodies) {
        Uses uses{body, functions, catalog, symbols, {}};
        for (Slot index = 0; index < body.nodes.size(); ++index) {
            auto& node = body.nodes[index];
            if (node.kind == Kind::field) {
                const auto& subject = body.nodes[node.inputs.front()];
                uses.field(node, subject.type, body, node);
                continue;
            }

            if (node.kind == Kind::instance) {
                auto token = "@" + node.text;
                for (const auto& member : body.nodes) {
                    if (member.kind != Kind::field && member.kind != Kind::parent) continue;
                    if (member.inputs.front() != index) continue;
                    token = body.fieldPath(member);
                    break;
                }
                symbols.instanceRead(node.text, {body.name, node.site, token, node.at});
                continue;
            }

            // A bare word in an Atom position is data unless a function owns it.
            const bool call = node.kind == Kind::call;
            if (call && node.type == "Atom" && node.inputs.empty() &&
                identifier(node.text) && !functions.count(node.text)) {
                node.kind = Kind::literal;
                continue;
            }
            if (!call && node.kind != Kind::reference) continue;
            const auto& name = body.callName(node);
            if (call && (name.empty() || library::find(name))) continue;
            if (!call && library::identity(name)) continue;

            if (!node.callee || functions.count(name)) {
                symbols.reference(body.name, node.site, "@" + name, node.at, call);
            }
            if (call) uses.call(node);
        }
        checkConstants(body, catalog, symbols);
    }

    symbols.resolve();
}

} // namespace strix::expression
