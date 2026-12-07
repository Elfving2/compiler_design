#include "list_decloration.h"



ListDecloration::checkType() {
    if (type != "int[]" && type != "float[]" && type != "boolean[]") {
        throw std::runtime_error("Invalid type for list declaration: " + type);
    }
}

ListDecloration::checkValueType() {
    const std::string expectedValueType = type.substr(0, type.size() - 2); // Remove the "[]" from the type
    // Throw an error if the valueType does not match the expectedValueType
    if (valueType != expectedValueType) {
        throw std::runtime_error("Value type does not match list type. Expected: " + expectedValueType + ", but got: " + valueType);
    }
}

ListDeclaration::ListDeclaration(const std::string & type, const std::string & valueType, const std::vector<std::string> & values, bool is_volatile) {
    this->type = type;
    this->valueType = valueType;
    this->values = values;
    this->is_volatile = is_volatile;

}