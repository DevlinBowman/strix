# Exercise the rebuilt compiler through its public command line. Each call
# links a fresh set of user functions and must return the expected outcome.
function(check_graph expression expected)
    execute_process(
        COMMAND "${TOOL}" run ${ARGN} "${expression}"
        RESULT_VARIABLE status
        OUTPUT_VARIABLE output
        ERROR_VARIABLE diagnostic
        OUTPUT_STRIP_TRAILING_WHITESPACE
    )

    if(NOT status EQUAL 0 OR NOT output STREQUAL expected)
        message(FATAL_ERROR "${expression} expected [${expected}], got [${output}]\n${diagnostic}")
    endif()
endfunction()

function(check_error expression pattern)
    execute_process(
        COMMAND "${TOOL}" run ${ARGN} "${expression}"
        RESULT_VARIABLE status
        ERROR_VARIABLE diagnostic
    )

    if(NOT status EQUAL 1 OR NOT diagnostic MATCHES "${pattern}")
        message(FATAL_ERROR "${expression} expected error [${pattern}], got [${diagnostic}]")
    endif()
endfunction()

set(collections checks/span.strix checks/collections.strix)
check_graph("Joined +(8 | 13 | 3)" "29" ${collections})
check_graph("DiscoverMax 4 9" "9" ${collections})
check_graph([[Section "a界🍏b" (-2) 2]] "🍏界" ${collections})
check_graph([[ColumnTotal +(+("one" | 9) | +("two" | 5)) 2]] "14" ${collections})
check_graph("Factorial 12" "479001600" ../tests/fixtures/functions/numbers.strix)
check_graph("Forward 5" "16" checks/slots.strix)
check_graph("Shadow true 4" "12" checks/slots.strix)
check_graph("Shadow false 4" "40" checks/slots.strix)
check_graph("DelayedCycle false" "7" checks/slots.strix)
check_graph([[Identity "text"]] "text" checks/slots.strix)
check_graph("123 ?type" "^Integer")
check_graph("^Strix.math.max 2 5" "5")
check_graph("-2147483648" "-2147483648")
check_graph([["a : # -> | // b"]] "a : # -> | // b")
check_graph("true or 1 / 0 == 1" "true")
check_graph("AdjustReading 20" "42" checks/inference.strix)
check_graph("EvenReading 10" "true" checks/inference.strix)
check_graph("OddReading 7" "true" checks/inference.strix)
check_graph("LargerWindow +(1 | 2) 3" "1 | 2 | 3" checks/inference.strix)
check_graph("LookupMinimum 8 5" "5" checks/inference.strix)
check_graph("Marker" "ready" checks/inference.strix)
check_graph("BothKinds" [[1 | "text"]] checks/inference.strix)

check_error("DelayedCycle true" "cyclic binding" checks/slots.strix)
check_error("Span +(1 | false)" "IncompatibleType" checks/span.strix)
check_error("1 +" "MalformedExpression.*<expression>:1")
check_error("2147483647 + 1" "IntegerOverflow")
check_error("UnknownFunction 8" "Undefined")
check_error("Strix.math.max 1 2" "Undefined")
check_error("@S.math.missing" "Undefined.*<expression>:1")
check_error("2" "duplicate source" checks/span.strix checks/span.strix)
check_error("2" "expected a source file" checks)
check_error("S.print 4" "requires an output context")
check_error("2" "Undefined.*Strix.Discovery.*collections.strix.*Joined.*Span" checks/collections.strix)
check_error("Missing + 1 / 0" "DivisionByZero.*Strix.Discovery")
check_error("(true).0" "IndexOutOfBounds.*Strix.Discovery")
check_error("true or Absent 4" "Undefined.*Strix.Discovery")
check_error("true or S.math.max 1" "InvalidArity.*Strix.Discovery")
check_error("true or 1 + false == 2" "IncompatibleType.*Strix.Discovery")
check_error("AdjustReading false" "IncompatibleType.*Strix.Discovery" checks/inference.strix)
check_error("S.math.sum +(1 | false)" "IncompatibleType.*Strix.Discovery")
check_error("S.math.min (2147483647 + 1) (1 / 0)" "IntegerOverflow.*Strix.Discovery")
