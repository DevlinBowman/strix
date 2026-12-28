# Parse source and interactive requests into the shared language model.
target_sources(strix_language PRIVATE
    expressions/addresses.cpp
    expressions/applications.cpp
    expressions/calls.cpp
    expressions/parse.cpp
    expressions/relations.cpp
    expressions/structure.cpp
    expressions/tokens.cpp
    read.cpp
    relations/syntax.cpp
    requests.cpp
    source/bindings.cpp
    source/capture.cpp
    source/members.cpp
    source/output.cpp
    source/records.cpp
    source/strings.cpp
)
