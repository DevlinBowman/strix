// Keep navigation and a proposed action local to this terminal session.
// Only the normal command dispatcher and a confirmed action can change play.
#pragma once

#include "application/completion/options.hpp"
#include "inspection/catalog.hpp"

#include <map>
#include <set>
#include <utility>

namespace strix::browser {

using inspection::Kind;
using inspection::Section;
using inspection::Target;

struct Tab {
    char key;
    const char* label;
    Section section;
};

inline constexpr Tab tabs[] = {
    {'w', "World", Section::world},
    {'u', "Universe", Section::universe},
    {'i', "Instances", Section::instances},
    {'a', "Actions", Section::actions},
    {'e', "Issues", Section::issues},
    {'c', "Collections", Section::collections},
    {'t', "Input log", Section::inputs},
};

enum class Branch { leaf, open, closed };
enum class Mode { list, search, command, arguments, result, detail, help, confirm };
enum Key { up = 256, down, left, right, home, end, pageUp, pageDown, backTab };

inline bool treeSection(Section section) {
    return section == Section::world || section == Section::instances;
}

struct Cursor {
    Section section = Section::world;
    std::optional<Target> focus;
    std::string query;
    int index = 0;

    bool tree() const {
        return !focus && query.empty() && treeSection(section);
    }
};

std::string notation(const World& world, const inspection::Link& link);
std::string context(const World& world, const Target& target, const inspection::Links& links);

struct Block {
    std::string text;
    std::optional<bool> matches = {};
};

struct Display {
    std::string heading;
    std::vector<Block> blocks;
    std::optional<bool> matches;
    std::size_t relationships = 0;
    const Report* report = nullptr;
};

class Model {
public:
    Model(World& world, ShowInstance show, std::shared_ptr<InputLog> log = {});

    Cursor cursor;
    inspection::Links rows;
    Mode mode = Mode::list;
    std::string input;
    completion::Menu hints;
    int choice = 0;
    std::string notice;
    Report overlay;
    bool overlaySupplied = false;
    int scroll = 0;

    const inspection::Link* current() const;
    Branch branch(int index) const;
    std::string inputLine() const;
    bool recalls(int code) const;
    std::string trail(int width) const;
    const World& live() const { return world; }
    Display display(const inspection::Link& row, bool expanded) const;
    Report detail() const;
    void read(Report report, Mode view = Mode::detail);
    bool canPreview() const;
    bool key(int code, int height, int lastLine = 0);

private:
    struct Position {
        Cursor cursor;
        std::optional<Target> selected;
    };

    World& world;
    ShowInstance show;
    std::shared_ptr<InputLog> log;
    std::vector<Position> history;
    std::map<Section, std::set<std::pair<Kind, std::string>>> folds;
    std::vector<Branch> branches;
    std::optional<Change> proposed;
    std::string proposedInput;
    Cursor beforeSearch;
    std::size_t recalled = 0;
    std::string draft;

    std::optional<Target> selected() const;
    void refresh(std::optional<Target> preferred = {});
    void outline(const std::optional<Target>& preferred);
    void fold(int code);
    void refreshAfterCommand();
    bool section(int code);
    void visit(Cursor next);
    void back();
    void open();
    void propose(const std::string& arguments = {});
    void commit();
    void startInput(Mode next, std::string initial = {});
    void suggest();
    void recall(int code);
    void edit(int code);
};

} // namespace strix::browser
