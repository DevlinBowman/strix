-- Give calls the same theme color as function declarations. Extmarks follow
-- edits between checks and disappear when the called name is deleted.
local api = vim.api
local namespace = api.nvim_create_namespace("strix.calls")
local M = {}

function M.clear(buf)
    api.nvim_buf_clear_namespace(buf, namespace, 0, -1)
end

function M.apply(buf, calls)
    M.clear(buf)
    if not calls then return end

    for _, site in ipairs(calls) do
        api.nvim_buf_set_extmark(buf, namespace, site.row - 1, site.col, {
            end_col = site.col + site.length,
            hl_group = "strixFunction",
            priority = vim.hl.priorities.semantic_tokens,
            invalidate = true,
            undo_restore = false,
            strict = false,
        })
    end
end

return M
