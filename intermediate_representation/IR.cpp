#include "IR.hpp"
#include <algorithm>
#include <stdexcept>

namespace {
std::vector<Node*> children(Node* n) { return {n->children.begin(), n->children.end()}; }
Node* part(Node* n, const std::string& type) {
    for (auto c : n->children) if (c->type == type) return c;
    return nullptr;
}
std::string declName(Node* n) { return part(n, "Identifier")->value; }
std::string declType(Node* n) { return part(n, "Type")->value; }
Node* initializer(Node* n) {
    bool seenType = false;
    for (auto c : n->children) {
        if (seenType) return c;
        if (c->type == "Type") seenType = true;
    }
    return nullptr;
}
std::string quoted(std::string s) {
    std::string out;
    for (char c : s) { if (c == '"' || c == '\\') out += '\\'; out += c; }
    return out;
}
}
BB* IR::newBlock() {
    function->blocks.emplace_back(new BB);
    BB* b = function->blocks.back().get();
    b->name = "B" + std::to_string(blockCounter++);
    return b;
}
Operand IR::temporary(const std::string& type) {
    Operand value{"tmp_" + std::to_string(temporaryCounter++), type};
    if (type != "void") function->locals.push_back(value);
    return value;
}
Operand IR::lookup(const std::string& name) const {
    for (auto i = scopes.rbegin(); i != scopes.rend(); ++i) {
        auto v = i->find(name);
        if (v != i->end()) return v->second;
    }
    auto cls = fields.find(function->owner);
    if (cls != fields.end()) {
        auto v = cls->second.find(name);
        if (v != cls->second.end()) return v->second;
    }
    auto v = globalNames.find(name);
    if (v != globalNames.end()) return v->second;
    throw std::runtime_error("IR: unknown variable " + name);
}
void IR::emit(const std::string& op, Operand result, std::vector<Operand> args) {
    block->instructions.push_back({op, result, args});
}
void IR::jump(BB* target) {
    if (block->terminated) return;
    emit("JUMP", {}, {{target->name, "label"}});
    block->successors.push_back(target);
    block->terminated = true;
}
void IR::branch(Operand condition, BB* yes, BB* no) {
    emit("IF", {}, {condition, {yes->name, "label"}, {no->name, "label"}});
    block->successors = {yes, no};
    block->terminated = true;
}
void IR::startFunction(const std::string& name, const std::string& owner,
                       const std::string& type, bool constructor) {
    functions.emplace_back();
    function = &functions.back();
    function->name = name; function->owner = owner;
    function->returnType = type; function->constructor = constructor;
    block = newBlock(); function->entry = block;
    scopes.clear(); scopes.emplace_back(); loops.clear();
}
Operand IR::call(Node* node, Operand receiver) {
    std::vector<Operand> args;
    // Evaluate every argument before emitting CALL: nested calls cannot consume
    // another call's partially collected arguments.
    Node* arguments = part(node, "Arguments");
    if (arguments) for (auto arg : arguments->children) args.push_back(expression(arg));
    std::string type, target;
    if (receiver.name.empty() && fields.count(node->value)) {
        type = node->value;
        target = node->value;
    } else {
        std::string owner = receiver.name.empty() ? function->owner : receiver.type;
        auto ret = returns.find(owner + "::" + node->value);
        if (ret == returns.end()) throw std::runtime_error("IR: unknown method " + node->value);
        type = ret->second;
        target = receiver.name.empty() ? "this->" + node->value : receiver.name + "." + node->value;
    }
    Operand result = type == "void" ? Operand{"", "void"} : temporary(type);
    args.insert(args.begin(), {target, "callee"});
    emit("CALL", result, args);
    return result;
}
Operand IR::expression(Node* node) {
    auto c = children(node);
    Operand result;
    size_t postfix = c.size();
    if (node->type == "Value") {
        result = {c.at(1)->value, c.at(0)->value}; postfix = 2;
        if (result.type == "float") result.name += "f";
    } else if (node->type == "Identifier") {
        result = lookup(node->value); postfix = 0;
    } else if (node->type == "function_call") {
        result = call(node); postfix = part(node, "Arguments") ? 1 : 0;
    } else if (node->type == "Array") {
        Operand array = expression(c.at(0));
        Operand index = expression(c.at(1)->children.front());
        result = temporary(array.type.substr(0, array.type.size()-2));
        emit("ARRAYACCESS", result, {array, index}); postfix = 2;
    } else if (node->type == "Array_literal") {
        std::vector<Operand> values;
        for (size_t i = 1; i < c.size() && c[i]->type != "function_call"; ++i) {
            values.push_back(expression(c[i])); postfix = i + 1;
        }
        result = temporary(c.at(0)->value + "[]");
        emit("NEWARRAY", result, values);
    } else if (node->type == "And" || node->type == "Or") {
        result = temporary("boolean");
        Operand left = expression(c.at(0));
        emit("ASSIGN", result, {left});
        BB* right = newBlock(); BB* after = newBlock();
        if (node->type == "And") branch(left, right, after);
        else branch(left, after, right);
        block = right;
        Operand value = expression(c.at(1));
        emit("ASSIGN", result, {value}); jump(after); block = after;
    } else {
        static const std::map<std::string, std::string> ops = {
            {"Add", "ADD"}, {"Minus", "SUB"}, {"Multiply", "MULT"}, {"Divide", "DIV"},
            {"Power", "POWER"}, {"Less_than", "LESS"}, {"Greater_than", "GREATER"},
            {"Less_than_or_equal_to", "LESSEQ"}, {"Greater_than_or_equal_to", "GREATEREQ"},
            {"Equal_to", "EQUAL"}, {"Not_equal_to", "NOTEQ"}, {"!", "NOT"}};
        auto op = ops.find(node->type);
        if (op == ops.end()) throw std::runtime_error("IR: unsupported expression " + node->type);
        Operand left = expression(c.at(0));
        std::vector<Operand> args{left};
        if (c.size() > 1) args.push_back(expression(c.at(1)));
        bool arithmetic = op->second == "ADD" || op->second == "SUB" || op->second == "MULT" ||
                          op->second == "DIV" || op->second == "POWER";
        std::string type = arithmetic ? left.type : "boolean";
        if (arithmetic && args.size() > 1 && args[1].type == "float") type = "float";
        result = temporary(type); emit(op->second, result, args);
    }
    // The parser attaches .length and method chains as children of the receiver.
    for (size_t i = postfix; i < c.size(); ++i) {
        if (c[i]->type != "function_call") throw std::runtime_error("IR: invalid postfix");
        if (c[i]->value == "length") {
            Operand length = temporary("int"); emit("LENGTH", length, {result}); result = length;
        } else result = call(c[i], result);
    }
    return result;
}
void IR::declaration(Node* node, bool existing) {
    std::string name = declName(node), type = declType(node);
    Operand value;
    if (existing) value = lookup(name);
    else {
        value = {"var_" + std::to_string(variableCounter++) + "_" + name, type};
        function->locals.push_back(value);
        // Initializers can refer to an outer binding with the same name.
    }
    if (Node* init = initializer(node)) {
        Operand rhs = expression(init); emit("ASSIGN", value, {rhs});
    }
    if (!existing) scopes.back()[name] = value;
}
void IR::statement(Node* node) {
    if (!node || block->terminated) return;
    auto c = children(node);
    if (node->type == "Block" || node->type == "ScopeBlock" || node->type == "Else") {
        scopes.emplace_back();
        for (auto stmt : c) statement(stmt);
        scopes.pop_back();
    } else if (node->type == "varDecl") declaration(node);
    else if (node->type == "Assign") {
        if (c.at(0)->type == "Array") {
            auto a = children(c[0]);
            Operand array = expression(a.at(0));
            Operand index = expression(a.at(1)->children.front());
            Operand rhs = expression(c.at(1)); emit("ARRAYASSIGN", array, {index, rhs});
        } else {
            Operand lhs = lookup(c.at(0)->value);
            Operand rhs = expression(c.at(1)); emit("ASSIGN", lhs, {rhs});
        }
    } else if (node->type == "Print" || node->type == "Read" || node->type == "Return") {
        if (node->type == "Read" && c.at(0)->type == "Array") {
            auto a = children(c[0]);
            Operand array = expression(a.at(0));
            Operand index = expression(a.at(1)->children.front());
            Operand value = temporary(array.type.substr(0, array.type.size()-2));
            emit("READ", value); emit("ARRAYASSIGN", array, {index, value});
        } else {
            Operand value = expression(c.at(0));
            if (node->type == "Print") emit("PRINT", {}, {value});
            else if (node->type == "Read") emit("READ", value);
            else { emit("RETURN", {}, {value}); block->terminated = true; }
        }
    } else if (node->type == "If_statement") {
        Operand condition = expression(c.at(0));
        BB* yes = newBlock(); BB* after = newBlock();
        BB* no = c.size() == 3 ? newBlock() : after;
        branch(condition, yes, no);
        block = yes; statement(c.at(1)); jump(after);
        if (c.size() == 3) { block = no; statement(c.at(2)); jump(after); }
        block = after;
    } else if (node->type == "For_loop") {
        scopes.emplace_back(); size_t i = 0;
        if ((c[i]->type == "Assign" || c[i]->type == "varDecl") && c[i]->value == "1") statement(c[i++]);
        Node* condition = nullptr;
        if (!(c.at(i)->type == "Assign" && c[i]->value == "2")) condition = c[i++];
        Node* update = c.at(i++); Node* body = c.at(i);
        BB* test = newBlock(); BB* step = newBlock(); BB* loop = newBlock(); BB* after = newBlock();
        jump(test); block = test;
        Operand cond = condition ? expression(condition) : Operand{"true", "boolean"};
        branch(cond, loop, after);
        loops.push_back({after, step});
        block = loop; statement(body); jump(step);
        block = step; statement(update); jump(test);
        loops.pop_back(); block = after; scopes.pop_back();
    } else if (node->type == "Break" || node->type == "Continue") {
        if (loops.empty()) throw std::runtime_error("IR: loop jump outside loop");
        jump(node->type == "Break" ? loops.back().first : loops.back().second);
    } else expression(node);
}
void IR::generate(Node* root) {
    functions.clear(); classes.clear(); globals.clear(); fields.clear(); returns.clear(); globalNames.clear();
    temporaryCounter = blockCounter = variableCounter = 0;
    auto top = children(root);
    bool standalone = root->type == "ScopeBlock";
    if (standalone) top.clear();
    for (auto n : top) {
        if (n->type == "Class") {
            ClassIR cls; cls.name = n->value; fields[cls.name];
            for (auto member : n->children) {
                if (member->type == "varDecl") {
                    Operand field{declName(member), declType(member)};
                    cls.fields.push_back(field); fields[cls.name][field.name] = {"this->" + field.name, field.type};
                } else if (member->type == "function_def") {
                    returns[cls.name + "::" + declName(member)] = part(member, "Return_type")->children.front()->value;
                }
            }
            classes.push_back(cls);
        } else if (n->type == "varDecl") {
            Operand value{"global_" + declName(n), declType(n)};
            globals.push_back(value); globalNames[declName(n)] = value;
        }
    }
    // Register all signatures before lowering bodies, allowing recursion/forward calls.
    for (auto n : top) if (n->type == "Class") {
        startFunction(n->value, n->value, "", true);
        for (auto member : n->children) if (member->type == "varDecl") declaration(member, true);
        emit("RETURN"); block->terminated = true;
        for (auto method : n->children) if (method->type == "function_def") {
            std::string name = declName(method);
            startFunction(name, n->value, returns.at(n->value + "::" + name));
            if (Node* params = part(method, "Parameters")) for (auto p : params->children) {
                Operand value{"var_" + std::to_string(variableCounter++) + "_" + declName(p), declType(p)};
                function->parameters.push_back(value); scopes.back()[declName(p)] = value;
            }
            statement(part(method, "ScopeBlock"));
            if (!block->terminated) { emit("RETURN"); block->terminated = true; }
        }
    }
    startFunction("main", "", "int");
    for (auto n : top) if (n->type == "varDecl") declaration(n, true);
    if (standalone) statement(root);
    else for (auto n : top) if (n->type == "Main") statement(n->children.front());
    if (!block->terminated) { emit("RETURN", {}, {{"0", "int"}}); block->terminated = true; }
}
void IR::generateCFG(const std::string& path) const {
    std::ofstream out(path);
    if (!out) throw std::runtime_error("Cannot write " + path);
    out << "digraph CFG {\nnode [shape=box,fontname=monospace];\n";
    size_t index = 0;
    for (const auto& f : functions) {
        out << "subgraph cluster_" << index++ << " {\nlabel=\"" << quoted(f.owner.empty() ? f.name : f.owner+"::"+f.name) << "\";\n";
        for (const auto& b : f.blocks) {
            out << b->name << " [label=\"" << b->name << ":\\l";
            for (const auto& t : b->instructions) {
                if (!t.result.name.empty()) out << quoted(t.result.name) << " = ";
                out << t.op;
                for (const auto& a : t.args) out << " " << quoted(a.name);
                out << "\\l";
            }
            out << "\"];\n";
            for (size_t i = 0; i < b->successors.size(); ++i) {
                out << b->name << " -> " << b->successors[i]->name;
                if (b->successors.size() == 2) out << " [label=\"" << (i == 0 ? "true" : "false") << "\"]";
                out << ";\n";
            }
        }
        out << "}\n";
    }
    out << "}\n";
}
