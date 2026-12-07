#include "codeGen.hpp"
#include <functional>
#include <set>
#include <stdexcept>

namespace {
std::string cppType(const std::string& type) {
    if (type == "boolean") return "bool";
    if (type.size() > 2 && type.substr(type.size()-2) == "[]")
        return "std::vector<" + cppType(type.substr(0, type.size()-2)) + ">";
    return type;
}
void signature(std::ostream& out, const CFG& f, bool qualified) {
    if (!f.constructor) out << cppType(f.returnType) << " ";
    if (qualified && !f.owner.empty()) out << f.owner << "::";
    out << f.name << "(";
    for (size_t i = 0; i < f.parameters.size(); ++i) {
        if (i) out << ", ";
        out << cppType(f.parameters[i].type) << " " << f.parameters[i].name;
    }
    out << ")";
}
void instruction(std::ostream& out, const TAC& t, const CFG& f, bool assembly) {
    const std::string& r = t.result.name;
    auto a = [&](size_t i) -> const std::string& { return t.args.at(i).name; };
    static const std::map<std::string, std::string> binary = {
        {"ADD", "+"}, {"SUB", "-"}, {"MULT", "*"}, {"DIV", "/"},
        {"LESS", "<"}, {"GREATER", ">"}, {"LESSEQ", "<="}, {"GREATEREQ", ">="},
        {"EQUAL", "=="}, {"NOTEQ", "!="}};
    bool numeric = t.op == "ADD" || t.op == "SUB" || t.op == "MULT" || t.op == "DIV";
    if (assembly && numeric) {
        bool floating = t.result.type == "float";
        std::string type = floating ? "float" : "int";
        out << "  { " << type << " lhs = " << a(0) << "; " << type << " rhs = " << a(1) << ";\n";
        if (floating) {
            std::string op = t.op == "ADD" ? "addss" : t.op == "SUB" ? "subss" : t.op == "MULT" ? "mulss" : "divss";
            out << "    asm volatile (\"" << op << " %1, %0\" : \"+x\"(lhs) : \"x\"(rhs));\n";
        } else if (t.op == "DIV") {
            out << "    asm volatile (\"cltd\\n\\tidivl %1\" : \"+a\"(lhs) : \"r\"(rhs) : \"edx\", \"cc\");\n";
        } else {
            std::string op = t.op == "ADD" ? "addl" : t.op == "SUB" ? "subl" : "imull";
            out << "    asm volatile (\"" << op << " %1, %0\" : \"+r\"(lhs) : \"r\"(rhs) : \"cc\");\n";
        }
        out << "    " << r << " = lhs; }\n";
    } else if (binary.count(t.op)) out << "  " << r << " = " << a(0) << " " << binary.at(t.op) << " " << a(1) << ";\n";
    else if (t.op == "ASSIGN") out << "  " << r << " = " << a(0) << ";\n";
    else if (t.op == "NOT") out << "  " << r << " = !" << a(0) << ";\n";
    else if (t.op == "POWER") out << "  " << r << " = std::pow(" << a(0) << ", " << a(1) << ");\n";
    else if (t.op == "PRINT") out << "  std::cout << " << a(0) << " << std::endl;\n";
    else if (t.op == "READ") out << "  std::cin >> " << r << ";\n";
    else if (t.op == "JUMP") out << "  goto " << a(0) << ";\n";
    else if (t.op == "IF") out << "  if (" << a(0) << ") goto " << a(1) << "; else goto " << a(2) << ";\n";
    else if (t.op == "RETURN") {
        out << "  return";
        if (!t.args.empty()) out << " " << a(0);
        else if (!f.constructor && f.returnType != "void") out << " {}";
        out << ";\n";
    } else if (t.op == "ARRAYACCESS") out << "  " << r << " = " << a(0) << "[" << a(1) << "];\n";
    else if (t.op == "ARRAYASSIGN") out << "  " << r << "[" << a(0) << "] = " << a(1) << ";\n";
    else if (t.op == "LENGTH") out << "  " << r << " = static_cast<int>(" << a(0) << ".size());\n";
    else if (t.op == "NEWARRAY") {
        out << "  " << r << " = {";
        for (size_t i = 0; i < t.args.size(); ++i) { if (i) out << ", "; out << a(i); }
        out << "};\n";
    } else if (t.op == "CALL") {
        out << "  "; if (!r.empty()) out << r << " = ";
        out << a(0) << "(";
        for (size_t i = 1; i < t.args.size(); ++i) { if (i > 1) out << ", "; out << a(i); }
        out << ");\n";
    } else throw std::runtime_error("Code generation: unsupported TAC " + t.op);
}
}
void codeGen::generateCode(const IR& ir, bool assembly, const std::string& path) const {
    std::ofstream out(path);
    if (!out) throw std::runtime_error("Cannot write " + path);
    out << "// Generated from TAC and CFG.\n#include <iostream>\n#include <vector>\n#include <cmath>\n\n";
    for (const auto& cls : ir.classes) out << "class " << cls.name << ";\n";
    // Order classes by value-field dependencies so C++ sees complete field types.
    std::set<std::string> emitted, active;
    std::function<void(const ClassIR&)> emitClass = [&](const ClassIR& cls) {
        if (emitted.count(cls.name)) return;
        if (!active.insert(cls.name).second) throw std::runtime_error("Cyclic class fields: " + cls.name);
        for (const auto& field : cls.fields) for (const auto& dep : ir.classes)
            if (field.type == dep.name) emitClass(dep);
        out << "\nclass " << cls.name << " {\npublic:\n";
        for (const auto& field : cls.fields) out << "  " << cppType(field.type) << " " << field.name << "{};\n";
        for (const auto& f : ir.functions) if (f.owner == cls.name) { out << "  "; signature(out, f, false); out << ";\n"; }
        out << "};\n";
        emitted.insert(cls.name); active.erase(cls.name);
    };
    for (const auto& cls : ir.classes) emitClass(cls);
    for (const auto& global : ir.globals) out << cppType(global.type) << " " << global.name << "{};\n";
    for (const auto& f : ir.functions) {
        out << "\n"; signature(out, f, true); out << " {\n";
        for (const auto& local : f.locals) out << "  " << cppType(local.type) << " " << local.name << "{};\n";
        out << "  goto " << f.entry->name << ";\n";
        std::set<const BB*> visited;
        std::function<void(const BB*)> visit = [&](const BB* b) {
            if (!visited.insert(b).second) return;
            out << b->name << ":\n";
            for (const auto& t : b->instructions) instruction(out, t, f, assembly);
            for (auto next : b->successors) visit(next);
        };
        visit(f.entry);
        out << "}\n";
    }
    if (!out) throw std::runtime_error("Failed writing " + path);
}
