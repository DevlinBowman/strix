// Keep navigation outside the document. Both panes show Strix source, with
// full discovery evidence available on demand through the existing inspector.
#include "inspector/list.hpp"
#include "inspector/text.hpp"

#include <algorithm>
#include <ostream>

namespace strix::browser {

static int document(const Model& model, const Display& selection, Text text, bool report) {
    const auto* row = model.current();
    const bool supplied = row && row->target.kind == Kind::supplied;
    if (!report) {
        text.report = selection.report;
        for (const auto& block : selection.blocks) {
            if (text.line >= text.height) break;
            if (text.line) ++text.line;
            text.code(block, supplied);
        }
        return 0;
    }

    text.scroll = model.scroll;
    if (model.mode == Mode::result || model.mode == Mode::help) text.top = 2;
    text.report = &model.overlay;
    text.code({model.overlay.text}, model.overlaySupplied, false, true);
    const int last = std::max(0, text.line - text.height);
    if (text.scroll > last) {
        text.scroll = last;
        text.line = 0;
        text.code({model.overlay.text}, model.overlaySupplied, false, true);
    }
    return last;
}

int draw(const Model& model, int width, int height, const Paint& paint) {
    const auto put = [&](int row, int col, int size, std::string_view text, Tone tone) {
        if (row < 0 || row >= height || col >= width || size < 1) return;
        paint(row, col, fit(text, std::min(size, width - col)), {tone});
    };
    if (width < 40 || height < 10) {
        put(0, 0, width, "Resize to 40 x 10 or larger   q quit", Tone::accent);
        return 0;
    }

    const int count = static_cast<int>(model.rows.size());
    const auto& page = model.cursor;
    const auto* row = model.current();
    const bool result = model.mode == Mode::result;
    const bool detail = model.mode == Mode::detail;
    const bool full = model.mode == Mode::help || model.mode == Mode::confirm || (result && width < 68);
    const auto progress = std::to_string(row ? page.index + 1 : 0) + " / " + std::to_string(count);
    const int available = width - static_cast<int>(progress.size()) - 2;
    const int logo = 9;
    std::string title = "  Inspection";
    if (page.focus) {
        title = "  ";
        for (const auto& tab : tabs) {
            if (tab.section == page.section && width >= 64) title += std::string(tab.label) + " / ";
        }
        title += model.trail(available - logo - static_cast<int>(title.size()));
    }

    put(0, 0, logo, "  STRIX", Tone::logo);
    put(0, logo, available - logo, title, Tone::bar);
    put(0, available, width - available, progress, Tone::hint);

    int tabWidth = 1;
    for (const auto& tab : tabs) tabWidth += 5 + std::string_view(tab.label).size();

    const bool padded = width >= tabWidth;
    const bool compact = width < tabWidth - 2 * static_cast<int>(std::size(tabs));
    int x = 1;
    for (const auto& tab : tabs) {
        const bool active = page.section == tab.section;
        if (compact && !active) continue;
        auto text = std::string(1, tab.key) + " " + tab.label;
        if (padded || compact) text = " " + text + " ";
        put(1, x, text.size(), text, active ? Tone::logo : Tone::dim);
        x += text.size() + 1;
    }
    if (compact) put(1, x, width - x, " Tab Next", Tone::dim);

    const int visible = pageSize(model.mode, height);
    int split = std::clamp(width * 37 / 100, 27, 50);
    if (width < 68) split = detail ? width * 2 / 5 : width;
    const auto& world = model.live();
    Display selection;
    if (!full) {
        if (page.focus) {
            const auto& focus = *page.focus;
            const bool instance = focus.kind == Kind::opening || focus.kind == Kind::instance;
            const auto source = instance ? notation(world, {focus}) : focus.name;
            const auto heading = "Links from " + source;
            const int room = result ? split - 2 : width - 3;
            put(2, 2, room, static_cast<int>(heading.size()) <= room ? heading : source, Tone::accent);
        }

        const int size = pageSize(Mode::list, height);
        const auto layout = listLayout(model);
        const int start = layout.start(page.index, size);
        if (!row) put(3, 1, split - 1, page.query.empty() ? "No entries" : "No matches", Tone::dim);

        Text list{world, paint, 2, split - 2, size};
        for (int i = start; i < count; ++i) {
            if (i > start) list.line += layout.gap(i);
            if (list.line >= size) break;

            const auto& link = model.rows[i];
            const bool active = i == page.index;
            const auto branch = model.branch(i);
            if (branch != Branch::leaf) {
                const auto marker = branch == Branch::open ? "-" : "+";
                paint(list.top + list.line, 0, marker, {Tone::accent, active});
            }

            auto item = model.display(link, active && !result);
            const auto heading = layout.heading(i, item.heading, list.width);
            list.code({heading, item.matches}, link.target.kind == Kind::supplied, active);
            if (active) selection = std::move(item);
        }
    }

    const int left = full ? 2 : split + 2;
    int last = 0;
    if (left < width - 1) {
        Text text{world, paint, left, width - left - 1, visible};
        last = document(model, selection, text, full || result || detail);
    }

    drawFooter(model, selection, width, height, last, paint);
    return last;
}

void snapshot(std::ostream& out, const World& world, const InputLog* log) {
    out << "Strix Inspection\n";
    for (const auto& tab : tabs) {
        if (tab.section == Section::inputs && log) {
            out << tab.label << " (" << log->entries().size() << ")\n";
            for (const auto& entry : log->entries()) out << "    " << entry.heading() << '\n';
            continue;
        }

        const auto entries = inspection::outline(world, tab.section);
        // Type headings group live records without increasing the instance count.
        const auto count = tab.section == Section::instances
            ? world.instances().size() + world.pending().size()
            : entries.size();
        out << tab.label << " (" << count << ")\n";
        const ListLayout layout{entries, treeSection(tab.section)};
        for (int i = 0; i < static_cast<int>(entries.size()); ++i) {
            if (layout.gap(i)) out << '\n';
            out << "    " << layout.heading(i, notation(world, entries[i])) << '\n';
        }
    }
}

} // namespace strix::browser
