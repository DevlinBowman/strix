// Explain a proposal using its recorded reads and original rulebook. Both
// terminal views can show the same result after the live World has moved on.
#include "inspection/reports/inspect.hpp"

#include <algorithm>
#include <ostream>

namespace strix {

void observation(std::ostream& out, const InstanceId& subject, const FieldRead& read) {
    out << "        ";
    if (const auto* id = std::get_if<InstanceId>(&read.subject)) {
        if (!(*id == subject)) out << '@' << id->name << '.';
    } else {
        printScalar(out, read.subject);
        out << '.';
    }

    out << read.field << " : ";
    printScalar(out, read.value);
    out << '\n';
}

void showArguments(std::ostream& out, const expression::Function& body,
                   const std::vector<Scalar>& values, std::size_t offset) {
    for (std::size_t i = 0; i < values.size(); ++i) {
        const auto& input = body.nodes.at(body.parameters.at(i + offset).slot);
        out << "    " << input.text << " : ";
        printScalar(out, values[i]);
        out << '\n';
    }
}

static void settlement(std::ostream& out, const Change& change, const strata::Proposal& write) {
    const auto* policy = change.policy();
    if (!policy) return;

    const auto& current = policy->nodes.at(policy->parameters.at(0).slot);
    const auto& proposed = policy->nodes.at(policy->parameters.at(1).slot);

    out << "    " << change.admission.rules->role(change.action()).result << " : @" << policy->name << '\n';
    out << "        " << current.text << " : ";
    printScalar(out, write.before);
    out << "\n        " << proposed.text << " : ";
    printScalar(out, write.proposed);
    out << "\n        -> ";
    printScalar(out, write.after);
    out << "\n\n";
}

static void calculation(std::ostream& out, const Change& change) {
    const auto& role = change.admission.rules->role(change.action());
    const auto& mutation = change.mutation();

    out << "    " << role.subject << " : @" << change.admission.subject.name << '\n';
    const auto& body = change.admission.rules->clauses.at(change.action());
    showArguments(out, body, change.arguments, 1);

    if (change.composition) {
        out << "\n    + " << mutation.key << " :\n";
        steps(out, *change.composition);
        return;
    }

    out << "\n    " << mutation.key << " :";
    const bool block = !mutation.entries.empty();
    if (block) out << '\n';

    for (std::size_t i = 0; i < change.writes.size(); ++i) {
        const auto& source = block ? mutation.entries.at(i) : mutation;
        const auto& write = change.writes[i];
        out << (block ? "        " : " ") << source.value << '\n';
        for (const auto& read : write.reads) observation(out, change.admission.subject, read);
        out << "        -> ";
        printScalar(out, write.proposed);
        out << "\n\n";

        settlement(out, change, write);
    }
}

static void operation(std::ostream& out, const Change& change, bool detailed) {
    out << change.action() << " " << change.admission.subject.name << '\n';
    if (detailed || change.composition) calculation(out, change);
    for (const auto& write : change.writes) {
        out << "    " << write.field << " : ";
        printScalar(out, write.before);
        out << " -> ";
        printScalar(out, write.after);
        out << '\n';
    }
}

void inspect(std::ostream& out, const Change& change) {
    operation(out, change, true);
}

void preview(std::ostream& out, const Preview& result, bool detailed) {
    const auto& change = result.change;
    const auto& rules = *change.admission.rules;
    const auto& id = change.admission.subject;
    operation(out, change, detailed || !change.arguments.empty() || !rules.role(change.action()).result.empty());

    for (const auto& item : result.membership) {
        out << "    ";
        const auto sameName = [&](const auto& write) { return write.field == item.selector; };
        if (std::any_of(change.writes.begin(), change.writes.end(), sameName)) out << '^';
        out << item.selector;
        if (!(item.subject == id)) out << " " << item.subject.name;
        out << " : " << (item.matches ? "false -> true" : "true -> false") << '\n';
        if (item.rejectedBy != item.selector) {
            out << "        " << rules.role(item.selector).subject << " : ^" << rules.selector(item.selector) << '\n';
        }

        for (const auto& name : item.actions) {
            out << "        " << name << "\n            " << rules.role(name).subject;
            out << " : ^" << rules.selector(name) << '\n';
        }
    }
}

void preview(std::ostream& out, const World& world, const std::string& action, const InstanceId& id) {
    preview(out, world.preview(action, id));
}

} // namespace strix
