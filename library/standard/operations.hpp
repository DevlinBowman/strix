// Keep native entry points independent of the registry that names and types them.
#pragma once

#include "standard/library.hpp"

namespace strix::library {

inline const std::string& text(const Value& input) {
    return std::get<std::string>(std::get<Scalar>(input));
}

inline Number integerValue(const Value& input) {
    return std::get<Number>(std::get<Scalar>(input));
}

namespace strings {
Value split(const Arguments& args, const Source& at);
Value join(const Arguments& args, const Source& at);
Value replace(const Arguments& args, const Source& at);
Value contains(const Arguments& args, const Source& at);
Value trim(const Arguments& args, const Source& at);
Value length(const Arguments& args, const Source& at);
Value find(const Arguments& args, const Source& at);
Value upper(const Arguments& args, const Source& at);
Value lower(const Arguments& args, const Source& at);
}

namespace collections {
Value first(const Arguments& args, const Source& at);
Value last(const Arguments& args, const Source& at);
Value at(const Arguments& args, const Source& at);
Value reverse(const Arguments& args, const Source& at);
Value sort(const Arguments& args, const Source& at);
Value unique(const Arguments& args, const Source& at);
Value append(const Arguments& args, const Source& at);
Value slice(const Arguments& args, const Source& at);
}

namespace math {
Value absolute(const Arguments& args, const Source& at);
Value minimum(const Arguments& args, const Source& at);
Value maximum(const Arguments& args, const Source& at);
Value clamp(const Arguments& args, const Source& at);
Value round(const Arguments& args, const Source& at);
Value sum(const Arguments& args, const Source& at);
Value average(const Arguments& args, const Source& at);
}

namespace conversion {
Value string(const Arguments& args, const Source& at);
Value integer(const Arguments& args, const Source& at);
Value boolean(const Arguments& args, const Source& at);
Value format(const Arguments& args, const Source& at);
}

namespace patterns {
Value match(const Arguments& args, const Source& at);
Value matches(const Arguments& args, const Source& at);
Value capture(const Arguments& args, const Source& at);
Value substitute(const Arguments& args, const Source& at);
}

} // namespace strix::library
