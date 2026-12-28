// Follow the existing symbol links to the deciding requirement, preserving the actual source sites.
#include "language/symbols.hpp"

namespace strix {
namespace {

std::string path(const std::string& name, const std::string& site) {
    if (site.empty() || site == "->") return name;
    return name + "." + site;
}

} // namespace

// Keep only addressable diagnostic metadata. Tags and notes never create dependency edges.
void Symbols::indexMessages(const std::string& owner, const Declaration& item) {
    Messages info;
    info.scope = layer;
    info.parent = item.parent;
    const auto collect = [](const Annotations& notes) {
        Annotations result;
        for (const auto& note : notes) {
            if (note.mark == '-' && note.key == "Message") result.push_back(note);
        }
        return result;
    };

    info.notes = collect(item.annotations);
    for (const auto& field : item.bindings) {
        auto notes = collect(field.annotations);
        if (!notes.empty()) info.bindings.emplace(field.key, std::move(notes));
    }
    if (!info.parent.empty() || !info.notes.empty() || !info.bindings.empty()) {
        messages.emplace(owner, std::move(info));
    }
}

void Symbols::explain(Diagnostic& finding, const std::string& owner, const std::string& site) const {
    finding.origin.layer = layer;
    if (symbol(owner) && owner != "_") {
        finding.origin.path = symbol(site) ? path(owner, site) : owner;
    }
    if (finding.classification != "Invalid") finding.layer = layer;

    auto name = origin(owner);
    for (auto left = messages.size(); left > 0; --left) {
        const auto item = messages.find(name);
        if (item == messages.end()) break;

        const auto& info = item->second;
        const auto binding = info.bindings.find(site);
        if (binding != info.bindings.end() &&
            finding.useMessage(binding->second, info.scope, path(name, site))) return;
        if (finding.useMessage(info.notes, info.scope, name)) return;

        name = info.parent;
    }
}

void Symbols::block(const std::string& name, std::string detail, const Source& at,
                    const std::string& site, const std::string& type) {
    Diagnostic finding{type, Phase::discovery, {layer, {}, at}, std::move(detail)};
    explain(finding, name, site);
    block(name, std::move(finding));
}

void Symbols::block(const std::string& name, Diagnostic finding) {
    entries.at(name).issue = std::move(finding);
}

std::optional<Diagnostic> Symbols::finding(const std::string& name, std::string& route) const {
    const auto* entry = find(name);
    if (!entry || entry->ready()) return {};

    route = name;
    auto target = name;
    std::vector<Site> links;
    while (entry->blockedBy) {
        const auto& [next, use] = *entry->blockedBy;
        if (!use.shared) {
            links.push_back({layer, path(use.owner, use.site), use.at});
            route = path(route, use.site);
            route += " -> " + (use.call ? use.token.substr(1) : use.token);
        }
        target = next;
        entry = &entries.at(next);
    }

    const auto at = entry->users.empty() ? Source{} : entry->users.front().at;
    auto finding = entry->issue ? *entry->issue :
        Diagnostic{"Undefined", Phase::discovery, {layer, target, at}, target + " [undefined]"};
    finding.dependencies = std::move(links);
    if (name == target) {
        for (const auto& use : entry->users) {
            finding.dependencies.push_back({layer, path(use.owner, use.site), use.at});
        }
    }
    finding.required = entry->expected;
    if (!entry->defined()) route += " [undefined]";
    else if (finding.operation.empty()) route += " " + finding.detail + " at " + finding.origin.at.location();
    else route += " " + finding.origin.at.location() + ": " + finding.detail;
    return finding;
}

std::optional<Diagnostic> Symbols::diagnostic(const std::string& name) const {
    std::string route;
    return finding(name, route);
}

void Symbols::require(const std::string& name) const {
    std::string route;
    auto issue = finding(name, route);
    if (!issue) return;

    if (!issue->operation.empty() && find(name)->issue) {
        route = issue->origin.at.location() + ": " + issue->detail;
    }
    throw Failure(std::move(*issue), route);
}

std::string Symbols::problem(const std::string& name) const {
    std::string route;
    finding(name, route);
    return route;
}

} // namespace strix
