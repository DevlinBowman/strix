// Share field and literal validation across catalogs and instance requests.
#pragma once

#include "language/catalog.hpp"

namespace strix {

struct NativeType {
    Source at;
    std::string description;
};

const std::map<std::string, NativeType>& primitives();
bool primitive(const std::string& name);
Scalar scalar(const Catalog& catalog, const std::string& type, const std::string& text, const Source& at);
void requireFields(const Definition& model, const Fields& values,
                   const std::string& subject, const Source& at);
Field fieldType(const Catalog& catalog, const Binding& binding);
std::string literalType(const std::string& value);
bool sequenceValue(const Value& value);
void normalizeSequence(Value& value, const Source& at);
Scalar orderedItem(const Catalog& catalog, const Binding& entry, const std::string& type,
                   const Catalog::LiveType& lookup);
Ordered orderedValues(const Catalog& catalog, const Binding& binding, const std::string& type = {},
                      const Catalog::LiveType& lookup = {});
Value fieldValue(const Catalog& catalog, const Field& field, const Binding& binding);

} // namespace strix
