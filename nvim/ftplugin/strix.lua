-- Keep navigation, formatting, inspection and diagnostics local to Strix buffers.
if vim.b.strix_attached then return end
vim.b.strix_attached = true

local buf = vim.api.nvim_get_current_buf()
local analysis = require("strix.analysis")
local navigation = require("strix.navigation")
local group = vim.api.nvim_create_augroup("strix_" .. buf, { clear = true })
require("strix.completion").attach(buf)
require("strix.query").attach(buf, nil, group)

local function attach(key, action, description)
    vim.keymap.set("n", key, function()
        navigation.request(action)
    end, { buffer = buf, desc = description })
end

attach("K", "hover", "Strix: hover")
attach("gd", "definition", "Strix: go to definition")
attach("grr", "references", "Strix: find references")

vim.api.nvim_buf_create_user_command(buf, "StrixDescribe", function(opts)
    require("strix.query").describe(buf, opts.line1, opts.line2)
end, { range = "%", desc = "Describe Strix source in the buffer or selected lines" })

vim.keymap.set("n", "<leader>sd", "<Cmd>StrixDescribe<CR>", { buffer = buf, desc = "Strix: describe file" })
vim.keymap.set("x", "<leader>sd", ":StrixDescribe<CR>", { buffer = buf, silent = true, desc = "Strix: describe selection" })

vim.api.nvim_buf_create_user_command(buf, "StrixFormat", function(opts)
    require("strix.format").apply(buf, opts.line1, opts.line2)
end, { range = "%", desc = "Align bindings and separate Strix declarations" })

vim.keymap.set("n", "<leader>ff", "<Cmd>StrixFormat<CR>", { buffer = buf, desc = "Strix: format buffer" })
vim.keymap.set("x", "<leader>ff", ":StrixFormat<CR>", { buffer = buf, silent = true, desc = "Strix: format selection" })

vim.api.nvim_buf_create_user_command(buf, "StrixCheck", function()
    navigation.request("check")
end, { desc = "Check Strix project" })

vim.api.nvim_create_autocmd({ "BufEnter", "BufWritePost", "TextChanged", "TextChangedI" }, {
    group = group,
    buffer = buf,
    callback = function()
        analysis.check(buf)
    end,
})
analysis.check(buf)

vim.b.undo_ftplugin = "lua require('strix.analysis').detach(" .. buf .. ")"
