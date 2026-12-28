// Separate navigation, text entry and confirmation so a keystroke in a
// search or an ordinary detail view can never authorize a state change.
#include "inspector/list.hpp"

#include <algorithm>

namespace strix::browser {

static const char* help = R"(Strix Inspection

w   World       u   Universe    i   Instances
a   Actions     e   Issues      c   Collections
t   Input log                   Tab / Shift-Tab   Cycle

j k / Up Down   Select a row
Left / Right    Collapse or expand, then go to parent or child
[ / ]           Collapse or expand all in World or Instances
Enter / l       Browse links from the selected row
Space           Toggle summary and details in the right pane
PgUp PgDn       Scroll details, results or the list
Esc / h         Close details, clear search or go back
g G             First or last row
/               Search names and types

With no links, Enter and Space both show details.
Enter on a collection command starts a preview.
Space or Esc closes a command result.

Select a rule to see its matches, or an instance
to see its current filters and available actions.
p               Preview a change
y               Apply the displayed preview
Esc             Cancel without applying

:               Open the Strix prompt
:help           Type this in the prompt for commands and the manual
Up / Down       Select a suggestion as you type
Up when empty   Recall history, then Down to return to your draft
Tab             Complete the current word without submitting
Enter           Run the typed command or preview the arguments
@ / ;           Inspect a definition or live instance
q               Leave Strix Inspection)";

static int advance(int position, int code, int height, int last) {
    if (code == 'g' || code == home) return 0;
    if (code == 'G' || code == end) return last;
    if (code == 'j' || code == down) return std::min(position + 1, last);
    if (code == 'k' || code == up) return std::max(position - 1, 0);
    if (code == pageDown) return std::min(position + height, last);
    if (code == pageUp) return std::max(position - height, 0);
    return position;
}

bool Model::key(int code, int height, int lastLine) {
    if (code == 3) return true;

    try {
        if (mode == Mode::command || mode == Mode::arguments || mode == Mode::search) {
            edit(code);
            return false;
        }

        notice.clear();
        if (mode != Mode::confirm) {
            if (section(code)) return false;
            if (code == '/' || code == ':' || code == '@' || code == ';') {
                beforeSearch = cursor;
                if (code == '/') startInput(Mode::search, cursor.query);
                else if (code == ':') startInput(Mode::command);
                else startInput(Mode::command, std::string(1, static_cast<char>(code)));
                return false;
            }
        }

        if (mode == Mode::help || mode == Mode::confirm) {
            if (code == 'y' && mode == Mode::confirm) {
                commit();
            } else if (code == 27 || code == ' ' || code == 'q' || code == left || code == 'h') {
                proposed.reset();
                mode = Mode::list;
            } else {
                scroll = advance(std::min(scroll, lastLine), code, height, lastLine);
            }
            return false;
        }

        const bool paging = code == pageDown || code == pageUp;
        if (paging && (mode == Mode::detail || (mode == Mode::result && lastLine))) {
            scroll = advance(std::min(scroll, lastLine), code, height, lastLine);
            return false;
        }

        if (cursor.tree() && (code == left || code == right || code == '[' || code == ']')) {
            if (mode == Mode::result) mode = Mode::list;
            fold(code);
            return false;
        }

        if (mode == Mode::result || mode == Mode::detail) {
            const bool closeDetail = mode == Mode::detail && (code == 'h' || code == left || code == 'q');
            if (code == 27 || code == ' ' || closeDetail) {
                mode = Mode::list;
                return false;
            }

            if (mode == Mode::result) mode = Mode::list;
        }

        if (code == 'q') return true;
        if (code == '?') read({help}, Mode::help);
        else if (code == ' ' && current()) read(detail());
        else if (code == 'p') propose();
        else if (code == 27 || code == left || code == 'h' || code == 127 || code == 8) {
            mode = Mode::list;
            back();
        } else if (code == right || code == 'l' || code == '\n' || code == '\r') {
            mode = Mode::list;
            open();
        } else if (paging) {
            const int lines = code == pageUp ? -height : height;
            cursor.index = listLayout(*this).move(cursor.index, lines);
        } else {
            const auto last = std::max(0, static_cast<int>(rows.size()) - 1);
            const auto previous = cursor.index;
            cursor.index = advance(cursor.index, code, height, last);
            if (mode == Mode::detail && cursor.index != previous) read(detail());
        }
        return false;
    } catch (const Refusal& error) {
        read(trace(error.decision), Mode::result);
    } catch (const Failure& failure) {
        if (failure.diagnostic.classification == "Unknown") notice = failure.what();
        else read(Report{describe(failure.diagnostic)}, Mode::result);
    } catch (const std::runtime_error& error) {
        notice = error.what();
    }

    if (cursor.section == Section::inputs) refreshAfterCommand();
    return false;
}

} // namespace strix::browser
