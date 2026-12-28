" Match Strix declaration roles and references with the active theme's colors.
if exists("b:current_syntax")
    finish
endif

syntax case match
syntax match strixOperator /#/
syntax match strixComment /^\s*\%(#\|\/\/\).*$/

syntax match strixDelimiter /:/
syntax match strixDeclaration /^\s*\zs::/ nextgroup=strixDefinition,strixType,strixAction,strixFunction skipwhite
syntax match strixDefinition /[A-Za-z][A-Za-z0-9_.]*/ contained
syntax match strixType /[A-Za-z][A-Za-z0-9_.]*\ze\s\+_\s*$/ contained
syntax match strixAction /[A-Za-z][A-Za-z0-9_.]*\ze\s\+\^Action\s*$/ contained
syntax match strixFunction /[A-Za-z][A-Za-z0-9_.]*\ze\s\+->/ contained
syntax match strixLive /^\s*\zs;/ nextgroup=strixInstance,strixTemplate skipwhite
syntax match strixInstance /[A-Za-z][A-Za-z0-9_.]*/ contained
syntax match strixTemplate /\<_\>/

syntax match strixField /\<\a\w*\>/
syntax match strixClause /^\s*\zs\%(is\|where\|target\|change\|if\|then\|else\)\ze\s*:/
syntax match strixReference /\^/ nextgroup=strixCategory
syntax match strixCategory /[A-Za-z][A-Za-z0-9_.]*/ contained
syntax match strixReference /@/ nextgroup=strixDefinition
syntax match strixOperator /[=!<>]=\|[=<>+*%\/|-]/
syntax match strixChanged /^\s*\zs\*\ze\s*\a\w*\s*:/
syntax match strixOperator /\%(\.\)\@<!\<\%(and\|or\|not\)\>\%(\s*:\)\@!/
syntax match strixReference /\$/ nextgroup=strixDefinition
syntax match strixAnnotation /^\s*\zs\%(-\s\+\|%\s*\)\a\w*/
syntax match strixArrow /->/
syntax match strixNumber /-\=\d\+\>/
syntax keyword strixBoolean true false
syntax match strixFunction /\%(\<S\|\^Strix\)\.\a\w*\%(\.\a\w*\)*/
syntax region strixString start=/"/ skip=/\\\\\|\\"/ end=/"/ oneline
syntax region strixString start=/'/ skip=/\\\\\|\\'/ end=/'/ oneline

highlight default link strixComment Comment
highlight default link strixDeclaration Delimiter
highlight default link strixLive Keyword
highlight default link strixType Type
highlight default link strixCategory Type
highlight default link strixDefinition Constant
highlight default link strixInstance Identifier
highlight default link strixTemplate Special
highlight default link strixAction Function
" Use the theme's amber accent so calls stand apart from blue ^Type references.
highlight default link strixFunction WarningMsg
highlight default link strixArrow Keyword
highlight default link strixAnnotation Special
highlight default link strixField Identifier
highlight default link strixClause Keyword
highlight default link strixDelimiter Delimiter
highlight default link strixReference Delimiter
highlight default link strixOperator Operator
highlight default link strixChanged Special
highlight default link strixNumber Number
highlight default link strixBoolean Boolean
highlight default link strixString String

let b:current_syntax = "strix"
