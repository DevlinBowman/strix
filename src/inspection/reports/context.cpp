// Present one subject's source and effective meaning together. A concrete
// rule check uses the same evidence and emphasis as ordinary Inspection.
#include "inspection/reports/report.hpp"
#include "inspection/reports/inspect.hpp"
#include "inspection/context.hpp"
#include "inspection/description/description.hpp"
#include "standard/library.hpp"

#include <algorithm>
#include <sstream>

namespace strix {
namespace {

using inspection::Context;

void observed(std::ostream& out, const std::vector<strata::Requirement>& checks) {
    for (const auto& step : checks) {
        for (const auto& path : step.sources) observed(out, path);
        for (const auto& path : step.tests) observed(out, path);
        if (step.reads.empty()) continue;

        out << "    Observed by  @" << step.name << '\n';
        std::vector<const FieldRead*> shown;
        for (const auto& read : step.reads) {
            const auto same = [&](const FieldRead* previous) {
                return previous->field == read.field && previous->subject == read.subject &&
                       previous->value == read.value;
            };
            if (std::any_of(shown.begin(), shown.end(), same)) continue;

            shown.push_back(&read);
            observation(out, {}, read);
        }
    }
}

void uses(std::ostream& out, const std::string& heading, const std::vector<inspection::FieldUse>& sites) {
    if (sites.empty()) return;

    out << "    " << heading << '\n';
    for (const auto& site : sites) expectation(out, site.requirement, site.model);
}

void block(std::ostream& out, const Declaration& item, const Declarations& declarations) {
    out << "# " << item.at.location() << '\n';
    source(out, item, {{}, {}, &declarations});
}

void sources(std::ostream& out, const Rulebook& rules, const Context& view) {
    const auto& name = view.model;
    if (view.lineage.size() > 1) {
        out << "    Lineage";
        for (const auto& type : view.lineage) out << "  ^" << type;
        out << '\n';
    }

    const auto kind = view.supplied ? inspection::Kind::supplied : inspection::Kind::symbol;
    const auto& declarations = inspection::definitions(rules, kind);
    for (const auto& item : view.sources) block(out, item, declarations);
    if (view.opening) block(out, *view.opening, declarations);

    if (view.provided) out << "    Supplied by the runtime\n";
    if (!view.derived.empty()) {
        out << "    Derived";
        for (const auto& field : view.derived) out << "  @" << field;
        out << '\n';
    }

    const auto* entry = rules.symbols.find(name);
    if (entry && !entry->ready() && !view.target.field.empty()) {
        out << "    " << rules.symbols.problem(name) << '\n';
    }
    uses(out, "Field requirements", view.requirements);
    uses(out, "Required by", view.consumers);
}

void definition(std::ostream& out, const World& world, const Context& view) {
    const auto& rules = world.rules();
    const auto& name = view.model;
    const auto* entry = rules.symbols.find(name);
    if (view.supplied) return inspectUniverse(out, rules, name);

    sources(out, rules, view);
    if (!entry) return;

    const auto function = rules.functions.find(name);
    if (function != rules.functions.end()) {
        signature(out, function->second, rules.declaration(name).result == "_", &rules);
    }
    if (rules.hasClause(name) || rules.peerGroup(name)) {
        const auto& role = rules.declaration(name).parent;
        const auto contract = inspection::declaration(world, {inspection::Kind::supplied, role});
        if (contract) {
            out << "    Contract\n";
            block(out, *contract, inspection::definitions(rules, inspection::Kind::supplied));
        }
        if (rules.hasClause(name) && entry->ready()) requirements(out, rules, name);
    }

    describe(out, rules.symbols, name, rules.declarations, nullptr, References::direct);
}

void live(std::ostream& out, const World& world, const ShowInstance& show, const InstanceId& id,
          const Context& view) {
    if (view.pending) {
        out << "    Pending  " << world.rules().symbols.problem(view.model) << '\n';
    } else {
        showLive(out, world, show, id);
        if (!view.incoming.empty()) out << "    Incoming\n";
        printFacts(out, view.incoming);
        if (view.connectionIssue) out << describe(*view.connectionIssue) << '\n';

        const auto& original = world.instance(id).originals;
        if (!original.empty()) out << "    Opening values\n";
        for (const auto& [key, value] : original) printField(out, key, value, false, {"    "});
    }
    sources(out, world.rules(), view);
}

void field(std::ostream& out, const World& world, const Context& view, const std::string& path) {
    const auto& target = view.target;
    const auto* id = std::get_if<InstanceId>(&target.owner);
    const auto holder = id ? id->name : view.model;
    const auto address = holder + "." + target.field;
    if (path != address) out << "    @" << path << " -> @" << address << '\n';

    if (target.value) printField(out, "@" + address, *target.value, view.original.has_value(), {});
    else if (view.pending) out << "    Pending  @" << address << '\n';
    else if (!id && world.rules().catalog.instantiable(view.model) && !view.sources.empty()) {
        out << "    Declared without a value  @" << address << '\n';
    } else if (view.sources.empty()) out << "    Unresolved  @" << address << '\n';

    if (view.original) printField(out, "Opening", *view.original, false, {});
    if (!view.valueType.empty()) out << "    Type  " << library::annotation(view.valueType) << '\n';

    bool following = false;
    for (const auto& read : view.evidence.reads) {
        if (read.subject == target.owner && read.field == target.field) continue;
        if (!following) out << "    Followed\n";
        following = true;
        observation(out, {}, read);
    }
    for (const auto& decision : view.evidence.decisions) observed(out, decision.lineage());

    if (id) {
        out << "    Holder  " << instanceHead(*id, view.model) << '\n';
        if (const auto* zone = world.zones().find(*id, target.field)) showCollection(out, world, *zone);
    }
    sources(out, world.rules(), view);
    if (!view.derived.empty()) {
        const auto& rules = world.rules();
        block(out, rules.declaration(target.field), rules.declarations);
    }
}

} // namespace

Report inspectContext(const World& world, const ShowInstance& show, const std::string& address,
                      const std::string& subject) {
    const auto path = address.substr(address.find('@') == 0 ? 1 : 0);
    std::ostringstream out;
    if (subject.empty() && (inspection::nativeDeclaration(path) || library::identity(path))) {
        inspectReference(out, world, show, path);
        return {out.str()};
    }

    const auto view = inspection::context(world, path);
    const auto& target = view.target;
    if (!subject.empty()) {
        if (!addressPath(subject.substr(subject.front() == '@' ? 1 : 0)) ||
            !target.field.empty() || !std::holds_alternative<Reference>(target.owner) ||
            !world.rules().selectsSubjects(view.model)) {
            throw std::runtime_error("expected :context <rule> <subject>");
        }

        const auto decision = world.eligibility(view.model, subjectId(world, subject));
        auto report = trace(decision);
        if (!decision.accepted()) out << "    Rejected by  " << decision.rejectedBy << '\n';
        observed(out, decision.lineage());
        uses(out, "Field requirements", view.requirements);
        out << "# " << world.rules().declaration(view.model).at.location() << '\n';
        report.text += "\n" + out.str();
        return report;
    }

    if (!target.field.empty()) {
        field(out, world, view, path);
    } else if (const auto* id = std::get_if<InstanceId>(&target.owner)) {
        live(out, world, show, *id, view);
    } else if (std::holds_alternative<Reference>(target.owner)) {
        definition(out, world, view);
    } else {
        printField(out, "@" + path, target.contents(path), false, {});
        if (!view.valueType.empty()) out << "    Type  " << library::annotation(view.valueType) << '\n';
    }
    return {out.str()};
}

} // namespace strix
