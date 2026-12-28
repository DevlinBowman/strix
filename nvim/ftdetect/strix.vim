" Recognize authored Strix rules when opening or creating a file.
augroup strix_filetype
    autocmd!
    autocmd BufRead,BufNewFile *.strix,strix.project,strix.workspace setfiletype strix
augroup END
