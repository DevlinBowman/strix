-- Feed the same candidates to native omni completion and nvim-cmp.
-- Let the active completion menu own selection, confirmation and key bindings.
local api = vim.api
local analysis = require("strix.analysis")
local protocol = require("strix.protocol")
local scope = require("strix.completion.scope")
local M = {}
local registered = false

local function items(row, before)
    local buf = api.nvim_get_current_buf()
    local index = analysis.index(buf)
    if not index then return {} end
    return scope.candidates(index, buf, protocol.path(buf), row, before)
end

function M.omni(findstart, base)
    local cursor = api.nvim_win_get_cursor(0)
    local before = api.nvim_get_current_line():sub(1, cursor[2])
    if findstart == 1 then return #before - #before:match("[%w_]*$") end

    local matches = items(cursor[1], before:gsub("[%w_]*$", "") .. base)
    for _, match in ipairs(matches) do
        match.kind = nil
        match.icase = 1
    end
    return matches
end

function M.attach(buf)
    vim.b[buf].strix_omnifunc = vim.bo[buf].omnifunc
    vim.bo[buf].omnifunc = "v:lua.require'strix.completion'.omni"
    if registered then return end

    local ok, cmp = pcall(require, "cmp")
    if not ok then return end

    local kinds = vim.lsp.protocol.CompletionItemKind
    local categories = {
        field = kinds.Field,
        clause = kinds.Property,
        ["local"] = kinds.Variable,
        contract = kinds.Interface,
        primitive = kinds.TypeParameter,
        library = kinds.Function,
        definition = kinds.Class,
        role = kinds.Interface,
        instance = kinds.Value,
        ["function"] = kinds.Function,
        rule = kinds.Function,
        state = kinds.EnumMember,
    }
    local source = {}
    function source:get_trigger_characters()
        return { "^", "@", "." }
    end

    function source:complete(request, callback)
        local context = request.context
        local matches = {}
        for _, entry in ipairs(items(context.cursor.row, context.cursor_before_line)) do
            table.insert(matches, { label = entry.word, kind = categories[entry.kind], detail = entry.menu })
        end
        callback(matches)
    end

    cmp.register_source("strix", source)
    local sources = vim.deepcopy(cmp.get_config().sources or {})
    table.insert(sources, 1, { name = "strix" })
    cmp.setup.filetype("strix", { sources = sources })
    registered = true
end

return M
