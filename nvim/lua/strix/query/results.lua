-- Reuse a read-only split for the latest prompt report in each tab. Leave
-- focus on the source and use the existing Strix syntax for the result.
local api = vim.api
local panels = {}
local M = {}

local function panel(tab, path, attach)
    local view = panels[tab]
    if view and api.nvim_win_is_valid(view.win) and api.nvim_win_get_buf(view.win) == view.buf then
        return view
    end

    local buf = api.nvim_create_buf(false, true)
    vim.bo[buf].bufhidden = "wipe"
    vim.bo[buf].syntax = "strix"
    api.nvim_buf_set_name(buf, "strix://inspection/" .. buf)
    local win = api.nvim_open_win(buf, false, {
        split = "below",
        win = -1,
        height = math.min(14, math.max(4, math.floor(vim.o.lines / 3))),
    })
    vim.wo[win].number = false
    vim.wo[win].relativenumber = false

    view = { win = win, buf = buf, path = path }
    panels[tab] = view
    attach(buf, function() return view.path end)
    vim.keymap.set("n", "q", "<Cmd>close<CR>", { buffer = buf, desc = "Close Strix inspection" })
    return view
end

function M.show(tab, path, key, title, text, attach)
    if api.nvim_get_current_tabpage() ~= tab then return end

    local view = panel(tab, path, attach)
    view.path = path
    view.key = key
    local lines = vim.split(text:gsub("\n$", ""), "\n", { plain = true })
    table.insert(lines, 1, "# " .. title)

    vim.bo[view.buf].modifiable = true
    api.nvim_buf_set_lines(view.buf, 0, -1, false, lines)
    vim.bo[view.buf].modifiable = false
    api.nvim_win_set_cursor(view.win, { 1, 0 })
end

function M.close(tab, path, key)
    local view = panels[tab]
    if not view then return end
    if view.path ~= path and (not key or view.key ~= key) then return end
    panels[tab] = nil
    if api.nvim_win_is_valid(view.win) and api.nvim_win_get_buf(view.win) == view.buf then
        api.nvim_win_close(view.win, true)
    end
end

return M
