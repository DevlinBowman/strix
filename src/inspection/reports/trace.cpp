// Follow a live decision from the request back through its authored declarations.
// The decision selects the bindings to emphasize. Never rerun a predicate here.
#include "inspection/reports/inspect.hpp"
#include "inspection/reports/report.hpp"
#include "language/universe/universe.hpp"

#include <algorithm>
#include <sstream>
#include <utility>

namespace strix {
namespace {

using Marks = std::map<std::string, Emphasis>;
using Outcome = Eligibility::Outcome;
using Path = std::vector<strata::Requirement>;

struct Stack {
    Report report;
    std::ostringstream out;
    int line = 1;
    std::string indent;

    SourceLayout layout(const Marks& marks, Emphasis head, const std::vector<Emphasis>* clauses = nullptr) {
        out << '\n';
        ++line;
        if (head != Emphasis::plain) report.lines.emplace(line, head);
        ++line;

        return {indent, [this, &marks, clauses, i = std::size_t{}](const std::string& key) mutable {
            if (clauses) {
                if (!key.empty()) ++i;
                if (i) report.lines.emplace(line, clauses->at(i - 1));
            } else {
                const auto mark = marks.find(key);
                if (mark != marks.end()) report.lines.emplace(line, mark->second);
            }
            ++line;
        }};
    }

    void declaration(const Declaration& item, const Marks& marks, Emphasis head = Emphasis::plain) {
        source(out, item, layout(marks, head));
    }
};

struct Reads {
    std::map<InstanceId, Marks> live;
    std::map<std::string, Marks> definitions;

    void collect(const Path& path) {
        for (const auto& test : path) {
            for (const auto& nested : test.sources) collect(nested);
            for (const auto& nested : test.tests) collect(nested);
            const auto focus = test.outcome == Outcome::failed ? Emphasis::failure : Emphasis::observed;
            for (const auto& read : test.reads) {
                if (const auto* id = std::get_if<InstanceId>(&read.subject)) {
                    live[*id][read.field] = focus;
                } else {
                    const auto& ref = std::get<Reference>(read.subject);
                    definitions[ref.name][read.field] = focus;
                }
            }
        }
    }
};

static void policy(Stack& stack, const Rulebook& rules, const Declaration& item,
                   const std::string& key, bool failed) {
    const auto& module = rules.universe->module();
    const auto& helper = rules.universe->policy(item.parent, key);
    const auto focus = failed ? Emphasis::failure : Emphasis::observed;

    stack.declaration(module.definitions.at(item.parent), {{key, focus}});
    stack.declaration(module.definitions.at(helper.name), {{"->", focus}});
}

// Repeated where and else bindings have distinct evidence. Use the actual
// order of the source bindings so later, undemanded tests remain dim.
static std::vector<Emphasis> clauses(const Rulebook& rules, const Declaration& item, const strata::Role& role,
                                     const strata::Requirement& step) {
    std::vector<Emphasis> marks;
    const bool peers = rules.peerGroup(subject(item));
    auto name = item.name;
    for (const auto& field : item.bindings) {
        if (field.key == role.subject) {
            marks.push_back(step.outcome == Outcome::blocked ? Emphasis::dependency : Emphasis::passed);
        } else if (peers) {
            const auto test = step.predicates.find(field.key);
            const bool requested = field.key == step.name ||
                std::find(step.requested.begin(), step.requested.end(), field.key) != step.requested.end();
            if (field.key == step.selected) marks.push_back(Emphasis::passed);
            else if (test == step.predicates.end()) marks.push_back(Emphasis::skipped);
            else if (requested && step.outcome == Outcome::failed) marks.push_back(Emphasis::failure);
            else marks.push_back(Emphasis::observed);
        } else if (field.key != role.expression) {
            name = field.value;
            marks.push_back(name == step.selected ? Emphasis::passed : Emphasis::skipped);
        } else {
            const auto test = step.predicates.find(name);
            if (test == step.predicates.end()) marks.push_back(Emphasis::skipped);
            else if (!role.result.empty()) marks.push_back(Emphasis::observed);
            else marks.push_back(test->second ? Emphasis::passed : Emphasis::failure);
        }
    }
    return marks;
}

static void branch(Stack& stack, const Rulebook& rules, Reads& reads, const Path& steps,
                   const std::string& enclosing = {}) {
    const auto level = stack.indent.size();

    // The path includes every requirement. Only its evaluated prefix has
    // predicate evidence, and an authored policy can skip its predicate.
    for (std::size_t i = steps.size() - 1; i > 0; --i) {
        const auto& step = steps[i];
        const auto& item = rules.declaration(step.name);
        const auto& role = rules.role(step.name);
        const bool failed = step.outcome == Outcome::failed;
        const bool blocked = step.outcome == Outcome::blocked;
        const bool action = role.effect == strata::Effect::update;
        const auto& key = action ? role.guard : role.result;

        auto marks = clauses(rules, item, role, step);
        auto head = failed && step.name == item.name ? Emphasis::failure : Emphasis::plain;
        if (!item.question.empty()) {
            // Both the prerequisite and the predicate occupy the header line.
            if (head == Emphasis::plain) head = marks.at(blocked ? 0 : 1);
            marks.erase(marks.begin(), marks.begin() + item.headerBindings());
        }
        source(stack.out, item, stack.layout({}, head, &marks));
        stack.indent += "    ";
        if (!blocked && !key.empty()) policy(stack, rules, item, key, failed);
        for (const auto& nested : step.sources) {
            branch(stack, rules, reads, nested, steps.front().name);
        }
        for (const auto& nested : step.tests) {
            branch(stack, rules, reads, nested, steps.front().name);
        }
    }

    // A nested predicate on the same model shares its enclosing declaration.
    if (steps.front().name != enclosing) {
        const auto& model = rules.declarations.at(steps.front().name);
        const bool mismatch = steps.front().outcome == Outcome::failed;
        stack.declaration(model, reads.definitions[model.name], mismatch ? Emphasis::failure : Emphasis::plain);
        reads.definitions.erase(model.name);
    }
    stack.indent.resize(level);
}

} // namespace

Report trace(const Eligibility& result) {
    const auto& rules = *result.rules;
    const auto& steps = result.lineage();
    Stack stack;
    stack.out << steps.back().name << " " << result.subject.name << " : ";
    stack.out << (result.accepted() ? "true" : "false") << '\n';

    Reads reads;
    reads.collect(steps);
    const auto instance = [&](const InstanceId& id, const Marks& marks) {
        const bool mismatch = steps.front().outcome == Outcome::failed && id == result.subject;
        const auto head = mismatch ? Emphasis::failure : Emphasis::plain;
        const auto& snapshot = result.observed.at(id);
        inspect(stack.out, id, snapshot, stack.layout(marks, head));
    };
    instance(result.subject, reads.live[result.subject]);

    branch(stack, rules, reads, steps);
    for (const auto& [id, record] : reads.live) {
        if (!(id == result.subject)) instance(id, record);
    }
    for (const auto& [name, marks] : reads.definitions) {
        stack.declaration(rules.declarations.at(name), marks);
    }

    stack.report.text = stack.out.str();
    return std::move(stack.report);
}

Report trace(const Refusal& failure) {
    auto result = trace(failure.decision);
    result.text += "\n" + describe(failure.diagnostic) + "\n";
    return result;
}

void inspect(std::ostream& out, const World& world, const std::string& name, const InstanceId& id) {
    out << trace(world.eligibility(name, id)).text;
}

} // namespace strix
