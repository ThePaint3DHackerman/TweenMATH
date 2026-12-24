#pragma once

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <functional>
#include <memory>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

namespace mathsynth {

static constexpr double kPi  = 3.14159265358979323846;
static constexpr double kTau = 6.28318530717958647692;
static constexpr double kE   = 2.71828182845904523536;

enum class OpCode : uint8_t {
    PushConst,
    LoadVar,     // operand = var slot index (0 = x, 1..N = user vars)
    StoreVar,    // operand = var slot index (pops value, stores it)
    Neg,
    Add,
    Sub,
    Mul,
    Div,
    Pow,
    Lt,
    Le,
    Gt,
    Ge,
    Eq,
    Ne,
    Sin,
    Cos,
    Tan,
    Tanh,
    Exp,
    Log,
    Sqrt,
    Abs,
    Floor,
    Ceil,
    Round,
    Sign,
    Mod,
    Min,
    Max,
    Clamp,
    // Control flow for short-circuit piecewise evaluation
    JumpIfZero,  // pops cond; if cond == 0, ip += operand
    Jump,        // ip += operand
    // User-defined 1-arg function call (inlined during compilation)
};

struct Instruction {
    OpCode op = OpCode::PushConst;
    int32_t operand = 0;
    double value = 0.0;
};

struct CompiledProgram {
    std::vector<Instruction> code;
    int32_t numVars = 1;       // slot 0 is always 'x'
    int32_t outputVarSlot = -1;
    std::string errorMessage;
    bool valid = false;

    double evaluate(double x) const noexcept {
        if (!valid || code.empty())
            return 0.0;

        double vars[64] = {};
        double stack[128] = {};
        vars[0] = x;
        int sp = 0;

        const size_t n = code.size();
        size_t ip = 0;
        while (ip < n) {
            const auto& ins = code[ip++];
            switch (ins.op) {
                case OpCode::PushConst:
                    if (sp < 128) stack[sp++] = ins.value;
                    break;
                case OpCode::LoadVar:
                    if (sp < 128) stack[sp++] = (ins.operand >= 0 && ins.operand < 64) ? vars[ins.operand] : 0.0;
                    break;
                case OpCode::StoreVar:
                    if (sp > 0) {
                        double v = stack[--sp];
                        if (ins.operand >= 0 && ins.operand < 64)
                            vars[ins.operand] = v;
                    }
                    break;
                case OpCode::Neg:
                    if (sp > 0) stack[sp - 1] = -stack[sp - 1];
                    break;
                case OpCode::Add:
                    if (sp >= 2) { stack[sp - 2] += stack[sp - 1]; --sp; }
                    break;
                case OpCode::Sub:
                    if (sp >= 2) { stack[sp - 2] -= stack[sp - 1]; --sp; }
                    break;
                case OpCode::Mul:
                    if (sp >= 2) { stack[sp - 2] *= stack[sp - 1]; --sp; }
                    break;
                case OpCode::Div:
                    if (sp >= 2) {
                        double b = stack[sp - 1];
                        stack[sp - 2] = (std::abs(b) > 1e-12) ? (stack[sp - 2] / b) : 0.0;
                        --sp;
                    }
                    break;
                case OpCode::Pow:
                    if (sp >= 2) {
                        double a = stack[sp - 2];
                        double b = stack[sp - 1];
                        double res = std::pow(a, b);
                        stack[sp - 2] = std::isfinite(res) ? res : 0.0;
                        --sp;
                    }
                    break;
                case OpCode::Lt:
                    if (sp >= 2) { stack[sp - 2] = (stack[sp - 2] < stack[sp - 1]) ? 1.0 : 0.0; --sp; }
                    break;
                case OpCode::Le:
                    if (sp >= 2) { stack[sp - 2] = (stack[sp - 2] <= stack[sp - 1]) ? 1.0 : 0.0; --sp; }
                    break;
                case OpCode::Gt:
                    if (sp >= 2) { stack[sp - 2] = (stack[sp - 2] > stack[sp - 1]) ? 1.0 : 0.0; --sp; }
                    break;
                case OpCode::Ge:
                    if (sp >= 2) { stack[sp - 2] = (stack[sp - 2] >= stack[sp - 1]) ? 1.0 : 0.0; --sp; }
                    break;
                case OpCode::Eq:
                    if (sp >= 2) { stack[sp - 2] = (std::abs(stack[sp - 2] - stack[sp - 1]) < 1e-9) ? 1.0 : 0.0; --sp; }
                    break;
                case OpCode::Ne:
                    if (sp >= 2) { stack[sp - 2] = (std::abs(stack[sp - 2] - stack[sp - 1]) >= 1e-9) ? 1.0 : 0.0; --sp; }
                    break;
                case OpCode::Sin:
                    if (sp > 0) stack[sp - 1] = std::sin(stack[sp - 1]);
                    break;
                case OpCode::Cos:
                    if (sp > 0) stack[sp - 1] = std::cos(stack[sp - 1]);
                    break;
                case OpCode::Tan:
                    if (sp > 0) {
                        double r = std::tan(stack[sp - 1]);
                        stack[sp - 1] = std::isfinite(r) ? std::clamp(r, -100.0, 100.0) : 0.0;
                    }
                    break;
                case OpCode::Tanh:
                    if (sp > 0) stack[sp - 1] = std::tanh(stack[sp - 1]);
                    break;
                case OpCode::Exp:
                    if (sp > 0) {
                        double v = std::clamp(stack[sp - 1], -60.0, 60.0);
                        stack[sp - 1] = std::exp(v);
                    }
                    break;
                case OpCode::Log:
                    if (sp > 0) stack[sp - 1] = (stack[sp - 1] > 1e-12) ? std::log(stack[sp - 1]) : -27.6;
                    break;
                case OpCode::Sqrt:
                    if (sp > 0) stack[sp - 1] = (stack[sp - 1] > 0.0) ? std::sqrt(stack[sp - 1]) : 0.0;
                    break;
                case OpCode::Abs:
                    if (sp > 0) stack[sp - 1] = std::abs(stack[sp - 1]);
                    break;
                case OpCode::Floor:
                    if (sp > 0) stack[sp - 1] = std::floor(stack[sp - 1]);
                    break;
                case OpCode::Ceil:
                    if (sp > 0) stack[sp - 1] = std::ceil(stack[sp - 1]);
                    break;
                case OpCode::Round:
                    if (sp > 0) stack[sp - 1] = std::round(stack[sp - 1]);
                    break;
                case OpCode::Sign:
                    if (sp > 0) {
                        double v = stack[sp - 1];
                        stack[sp - 1] = (v > 0.0) ? 1.0 : ((v < 0.0) ? -1.0 : 0.0);
                    }
                    break;
                case OpCode::Mod:
                    if (sp >= 2) {
                        double a = stack[sp - 2];
                        double b = stack[sp - 1];
                        // Mathematical Euclidean modulo matching Desmos for negative x
                        stack[sp - 2] = (std::abs(b) > 1e-12) ? (a - b * std::floor(a / b)) : 0.0;
                        --sp;
                    }
                    break;
                case OpCode::Min:
                    if (sp >= 2) { stack[sp - 2] = std::min(stack[sp - 2], stack[sp - 1]); --sp; }
                    break;
                case OpCode::Max:
                    if (sp >= 2) { stack[sp - 2] = std::max(stack[sp - 2], stack[sp - 1]); --sp; }
                    break;
                case OpCode::Clamp:
                    if (sp >= 3) {
                        double v = stack[sp - 3];
                        double lo = stack[sp - 2];
                        double hi = stack[sp - 1];
                        if (lo > hi) std::swap(lo, hi);
                        stack[sp - 3] = std::clamp(v, lo, hi);
                        sp -= 2;
                    }
                    break;
                case OpCode::JumpIfZero:
                    if (sp > 0) {
                        double c = stack[--sp];
                        if (c == 0.0)
                            ip = static_cast<size_t>(static_cast<int64_t>(ip) + ins.operand);
                    }
                    break;
                case OpCode::Jump:
                    ip = static_cast<size_t>(static_cast<int64_t>(ip) + ins.operand);
                    break;
            }
        }

        double result = 0.0;
        if (outputVarSlot >= 0 && outputVarSlot < 64)
            result = vars[outputVarSlot];
        else if (sp > 0)
            result = stack[sp - 1];

        return std::isfinite(result) ? result : 0.0;
    }
};

class MathCompiler {
public:
    static std::shared_ptr<CompiledProgram> compile(const std::string& source) {
        MathCompiler compiler;
        return compiler.compileInternal(source);
    }

private:
    enum class TokType {
        End, Number, Ident,
        Plus, Minus, Star, Slash, Caret,
        LParen, RParen, Comma,
        Lt, Le, Gt, Ge, Eq, Ne, Assign
    };

    struct Token {
        TokType type = TokType::End;
        std::string text;
        double number = 0.0;
    };

    struct ExprNode {
        enum class Kind { Number, Var, UnaryNeg, Binary, Call, Piecewise } kind = Kind::Number;
        double number = 0.0;
        std::string name;
        TokType op = TokType::Plus;
        std::vector<std::unique_ptr<ExprNode>> args;
    };

    struct VarDef {
        std::string name;
        std::string rhs;
        std::unique_ptr<ExprNode> ast;
        int lineNum = 0;
    };

    struct FuncDef {
        std::string name;
        std::string paramName;
        std::string rhs;
        std::unique_ptr<ExprNode> ast;
        int lineNum = 0;
    };

    std::vector<Token> tokens;
    size_t pos = 0;
    std::string err;

    static std::string trim(const std::string& s) {
        size_t a = 0;
        while (a < s.size() && std::isspace(static_cast<unsigned char>(s[a]))) ++a;
        size_t b = s.size();
        while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) --b;
        return s.substr(a, b - a);
    }

    bool tokenize(const std::string& s) {
        tokens.clear();
        pos = 0;
        size_t i = 0;
        const size_t n = s.size();
        while (i < n) {
            char c = s[i];
            if (std::isspace(static_cast<unsigned char>(c))) { ++i; continue; }
            if (std::isdigit(static_cast<unsigned char>(c)) || (c == '.' && i + 1 < n && std::isdigit(static_cast<unsigned char>(s[i + 1])))) {
                size_t start = i;
                while (i < n && (std::isdigit(static_cast<unsigned char>(s[i])) || s[i] == '.')) ++i;
                if (i < n && (s[i] == 'e' || s[i] == 'E')) {
                    size_t expStart = i++;
                    if (i < n && (s[i] == '+' || s[i] == '-')) ++i;
                    if (i < n && std::isdigit(static_cast<unsigned char>(s[i]))) {
                        while (i < n && std::isdigit(static_cast<unsigned char>(s[i]))) ++i;
                    } else {
                        i = expStart;
                    }
                }
                Token t;
                t.type = TokType::Number;
                t.text = s.substr(start, i - start);
                t.number = std::stod(t.text);
                tokens.push_back(t);
                continue;
            }
            if (std::isalpha(static_cast<unsigned char>(c)) || c == '_') {
                size_t start = i;
                while (i < n && (std::isalnum(static_cast<unsigned char>(s[i])) || s[i] == '_')) ++i;
                Token t;
                t.type = TokType::Ident;
                t.text = s.substr(start, i - start);
                tokens.push_back(t);
                continue;
            }
            // Two-char operators
            if (i + 1 < n) {
                std::string two = s.substr(i, 2);
                if (two == "<=") { tokens.push_back({TokType::Le, two, 0}); i += 2; continue; }
                if (two == ">=") { tokens.push_back({TokType::Ge, two, 0}); i += 2; continue; }
                if (two == "==") { tokens.push_back({TokType::Eq, two, 0}); i += 2; continue; }
                if (two == "!=") { tokens.push_back({TokType::Ne, two, 0}); i += 2; continue; }
            }
            switch (c) {
                case '+': tokens.push_back({TokType::Plus, "+", 0}); break;
                case '-': tokens.push_back({TokType::Minus, "-", 0}); break;
                case '*': tokens.push_back({TokType::Star, "*", 0}); break;
                case '/': tokens.push_back({TokType::Slash, "/", 0}); break;
                case '^': tokens.push_back({TokType::Caret, "^", 0}); break;
                case '(': tokens.push_back({TokType::LParen, "(", 0}); break;
                case ')': tokens.push_back({TokType::RParen, ")", 0}); break;
                case ',': tokens.push_back({TokType::Comma, ",", 0}); break;
                case '<': tokens.push_back({TokType::Lt, "<", 0}); break;
                case '>': tokens.push_back({TokType::Gt, ">", 0}); break;
                case '=': tokens.push_back({TokType::Assign, "=", 0}); break;
                default:
                    err = std::string("Unexpected character '") + c + "'";
                    return false;
            }
            ++i;
        }
        tokens.push_back({TokType::End, "", 0});
        return true;
    }

    const Token& peek() const { return tokens[pos]; }
    Token consume() { return tokens[pos++]; }

    std::unique_ptr<ExprNode> parseComparison() {
        auto left = parseAddSub();
        if (!left) return nullptr;
        while (peek().type == TokType::Lt || peek().type == TokType::Le ||
               peek().type == TokType::Gt || peek().type == TokType::Ge ||
               peek().type == TokType::Eq || peek().type == TokType::Ne) {
            TokType op = consume().type;
            auto right = parseAddSub();
            if (!right) return nullptr;
            auto node = std::make_unique<ExprNode>();
            node->kind = ExprNode::Kind::Binary;
            node->op = op;
            node->args.push_back(std::move(left));
            node->args.push_back(std::move(right));
            left = std::move(node);
        }
        return left;
    }

    std::unique_ptr<ExprNode> parseAddSub() {
        auto left = parseMulDiv();
        if (!left) return nullptr;
        while (peek().type == TokType::Plus || peek().type == TokType::Minus) {
            TokType op = consume().type;
            auto right = parseMulDiv();
            if (!right) return nullptr;
            auto node = std::make_unique<ExprNode>();
            node->kind = ExprNode::Kind::Binary;
            node->op = op;
            node->args.push_back(std::move(left));
            node->args.push_back(std::move(right));
            left = std::move(node);
        }
        return left;
    }

    std::unique_ptr<ExprNode> parseMulDiv() {
        auto left = parseUnary();
        if (!left) return nullptr;
        while (peek().type == TokType::Star || peek().type == TokType::Slash) {
            TokType op = consume().type;
            auto right = parseUnary();
            if (!right) return nullptr;
            auto node = std::make_unique<ExprNode>();
            node->kind = ExprNode::Kind::Binary;
            node->op = op;
            node->args.push_back(std::move(left));
            node->args.push_back(std::move(right));
            left = std::move(node);
        }
        return left;
    }

    std::unique_ptr<ExprNode> parseUnary() {
        if (peek().type == TokType::Minus) {
            consume();
            auto operand = parseUnary();
            if (!operand) return nullptr;
            auto node = std::make_unique<ExprNode>();
            node->kind = ExprNode::Kind::UnaryNeg;
            node->args.push_back(std::move(operand));
            return node;
        }
        if (peek().type == TokType::Plus) {
            consume();
            return parseUnary();
        }
        return parsePower();
    }

    std::unique_ptr<ExprNode> parsePower() {
        auto base = parsePrimary();
        if (!base) return nullptr;
        if (peek().type == TokType::Caret) {
            consume();
            auto expNode = parseUnary(); // right-associative, allows a^-b
            if (!expNode) return nullptr;
            auto node = std::make_unique<ExprNode>();
            node->kind = ExprNode::Kind::Binary;
            node->op = TokType::Caret;
            node->args.push_back(std::move(base));
            node->args.push_back(std::move(expNode));
            return node;
        }
        return base;
    }

    std::unique_ptr<ExprNode> parsePrimary() {
        if (peek().type == TokType::Number) {
            auto t = consume();
            auto node = std::make_unique<ExprNode>();
            node->kind = ExprNode::Kind::Number;
            node->number = t.number;
            return node;
        }
        if (peek().type == TokType::Ident) {
            auto t = consume();
            if (peek().type == TokType::LParen) {
                consume(); // '('
                auto node = std::make_unique<ExprNode>();
                node->name = t.text;
                node->kind = (t.text == "piecewise") ? ExprNode::Kind::Piecewise : ExprNode::Kind::Call;
                if (peek().type != TokType::RParen) {
                    while (true) {
                        auto arg = parseComparison();
                        if (!arg) return nullptr;
                        node->args.push_back(std::move(arg));
                        if (peek().type == TokType::Comma) {
                            consume();
                        } else {
                            break;
                        }
                    }
                }
                if (peek().type != TokType::RParen) {
                    err = "Expected ')' after arguments to " + t.text;
                    return nullptr;
                }
                consume();
                return node;
            }
            auto node = std::make_unique<ExprNode>();
            node->kind = ExprNode::Kind::Var;
            node->name = t.text;
            return node;
        }
        if (peek().type == TokType::LParen) {
            consume();
            auto inner = parseComparison();
            if (!inner) return nullptr;
            if (peek().type != TokType::RParen) {
                err = "Expected ')'";
                return nullptr;
            }
            consume();
            return inner;
        }
        err = "Unexpected token '" + peek().text + "'";
        return nullptr;
    }

    std::unique_ptr<ExprNode> parseExpression(const std::string& exprStr) {
        if (!tokenize(exprStr)) return nullptr;
        auto ast = parseComparison();
        if (!ast) return nullptr;
        if (peek().type != TokType::End) {
            err = "Unexpected trailing token '" + peek().text + "'";
            return nullptr;
        }
        return ast;
    }

    void collectDeps(const ExprNode* node,
                     const std::unordered_map<std::string, FuncDef>& funcs,
                     const std::string& boundParam,
                     std::vector<std::string>& deps) {
        if (!node) return;
        if (node->kind == ExprNode::Kind::Var) {
            if (node->name != boundParam && node->name != "x" &&
                node->name != "pi" && node->name != "tau" && node->name != "e") {
                deps.push_back(node->name);
            }
        } else if (node->kind == ExprNode::Kind::Call) {
            auto it = funcs.find(node->name);
            if (it != funcs.end()) {
                collectDeps(it->second.ast.get(), funcs, it->second.paramName, deps);
            }
        }
        for (const auto& a : node->args)
            collectDeps(a.get(), funcs, boundParam, deps);
    }

    bool emitNode(const ExprNode* node,
                  std::vector<Instruction>& code,
                  const std::unordered_map<std::string, int32_t>& varSlots,
                  const std::unordered_map<std::string, FuncDef>& funcs,
                  const std::string& inlineParamName,
                  int32_t inlineParamSlot,
                  int inlineDepth) {
        if (!node) return false;
        if (inlineDepth > 8) {
            err = "Function call recursion limit exceeded";
            return false;
        }
        switch (node->kind) {
            case ExprNode::Kind::Number:
                code.push_back({OpCode::PushConst, 0, node->number});
                return true;

            case ExprNode::Kind::Var: {
                if (node->name == inlineParamName && inlineParamSlot >= 0) {
                    code.push_back({OpCode::LoadVar, inlineParamSlot, 0.0});
                    return true;
                }
                if (node->name == "pi")  { code.push_back({OpCode::PushConst, 0, kPi});  return true; }
                if (node->name == "tau") { code.push_back({OpCode::PushConst, 0, kTau}); return true; }
                if (node->name == "e")   { code.push_back({OpCode::PushConst, 0, kE});   return true; }
                auto it = varSlots.find(node->name);
                if (it == varSlots.end()) {
                    err = "Undefined variable '" + node->name + "'";
                    return false;
                }
                code.push_back({OpCode::LoadVar, it->second, 0.0});
                return true;
            }

            case ExprNode::Kind::UnaryNeg:
                if (!emitNode(node->args[0].get(), code, varSlots, funcs, inlineParamName, inlineParamSlot, inlineDepth))
                    return false;
                code.push_back({OpCode::Neg, 0, 0.0});
                return true;

            case ExprNode::Kind::Binary: {
                if (!emitNode(node->args[0].get(), code, varSlots, funcs, inlineParamName, inlineParamSlot, inlineDepth))
                    return false;
                if (!emitNode(node->args[1].get(), code, varSlots, funcs, inlineParamName, inlineParamSlot, inlineDepth))
                    return false;
                switch (node->op) {
                    case TokType::Plus:  code.push_back({OpCode::Add, 0, 0}); break;
                    case TokType::Minus: code.push_back({OpCode::Sub, 0, 0}); break;
                    case TokType::Star:  code.push_back({OpCode::Mul, 0, 0}); break;
                    case TokType::Slash: code.push_back({OpCode::Div, 0, 0}); break;
                    case TokType::Caret: code.push_back({OpCode::Pow, 0, 0}); break;
                    case TokType::Lt:    code.push_back({OpCode::Lt,  0, 0}); break;
                    case TokType::Le:    code.push_back({OpCode::Le,  0, 0}); break;
                    case TokType::Gt:    code.push_back({OpCode::Gt,  0, 0}); break;
                    case TokType::Ge:    code.push_back({OpCode::Ge,  0, 0}); break;
                    case TokType::Eq:    code.push_back({OpCode::Eq,  0, 0}); break;
                    case TokType::Ne:    code.push_back({OpCode::Ne,  0, 0}); break;
                    default: err = "Unknown binary operator"; return false;
                }
                return true;
            }

            case ExprNode::Kind::Piecewise: {
                // piecewise(c1, v1, c2, v2, ..., [default])
                const size_t nArgs = node->args.size();
                if (nArgs < 2) {
                    err = "piecewise() requires at least 2 arguments";
                    return false;
                }
                const size_t nPairs = nArgs / 2;
                const bool hasDefault = (nArgs % 2 == 1);
                std::vector<size_t> endJumps;

                for (size_t i = 0; i < nPairs; ++i) {
                    if (!emitNode(node->args[2 * i].get(), code, varSlots, funcs, inlineParamName, inlineParamSlot, inlineDepth))
                        return false;
                    size_t jzIndex = code.size();
                    code.push_back({OpCode::JumpIfZero, 0, 0.0});
                    if (!emitNode(node->args[2 * i + 1].get(), code, varSlots, funcs, inlineParamName, inlineParamSlot, inlineDepth))
                        return false;
                    endJumps.push_back(code.size());
                    code.push_back({OpCode::Jump, 0, 0.0});
                    code[jzIndex].operand = static_cast<int32_t>(code.size() - jzIndex - 1);
                }

                if (hasDefault) {
                    if (!emitNode(node->args[nArgs - 1].get(), code, varSlots, funcs, inlineParamName, inlineParamSlot, inlineDepth))
                        return false;
                } else {
                    code.push_back({OpCode::PushConst, 0, 0.0});
                }

                for (size_t jIdx : endJumps) {
                    code[jIdx].operand = static_cast<int32_t>(code.size() - jIdx - 1);
                }
                return true;
            }

            case ExprNode::Kind::Call: {
                // Check user-defined 1-arg function first
                auto fit = funcs.find(node->name);
                if (fit != funcs.end()) {
                    if (node->args.size() != 1) {
                        err = "Function '" + node->name + "' expects 1 argument";
                        return false;
                    }
                    if (!emitNode(node->args[0].get(), code, varSlots, funcs, inlineParamName, inlineParamSlot, inlineDepth))
                        return false;
                    int32_t paramSlot = 55 + inlineDepth; // dedicated temp slots 55..63
                    code.push_back({OpCode::StoreVar, paramSlot, 0.0});
                    return emitNode(fit->second.ast.get(), code, varSlots, funcs, fit->second.paramName, paramSlot, inlineDepth + 1);
                }

                // Built-in functions
                auto checkArity = [&](size_t expected) -> bool {
                    if (node->args.size() != expected) {
                        err = "Function '" + node->name + "' expects " + std::to_string(expected) + " argument(s)";
                        return false;
                    }
                    return true;
                };

                for (const auto& a : node->args) {
                    if (!emitNode(a.get(), code, varSlots, funcs, inlineParamName, inlineParamSlot, inlineDepth))
                        return false;
                }

                const auto& fn = node->name;
                if (fn == "sin")   { if (!checkArity(1)) return false; code.push_back({OpCode::Sin,   0, 0}); return true; }
                if (fn == "cos")   { if (!checkArity(1)) return false; code.push_back({OpCode::Cos,   0, 0}); return true; }
                if (fn == "tan")   { if (!checkArity(1)) return false; code.push_back({OpCode::Tan,   0, 0}); return true; }
                if (fn == "tanh")  { if (!checkArity(1)) return false; code.push_back({OpCode::Tanh,  0, 0}); return true; }
                if (fn == "exp")   { if (!checkArity(1)) return false; code.push_back({OpCode::Exp,   0, 0}); return true; }
                if (fn == "log")   { if (!checkArity(1)) return false; code.push_back({OpCode::Log,   0, 0}); return true; }
                if (fn == "ln")    { if (!checkArity(1)) return false; code.push_back({OpCode::Log,   0, 0}); return true; }
                if (fn == "sqrt")  { if (!checkArity(1)) return false; code.push_back({OpCode::Sqrt,  0, 0}); return true; }
                if (fn == "abs")   { if (!checkArity(1)) return false; code.push_back({OpCode::Abs,   0, 0}); return true; }
                if (fn == "floor") { if (!checkArity(1)) return false; code.push_back({OpCode::Floor, 0, 0}); return true; }
                if (fn == "ceil")  { if (!checkArity(1)) return false; code.push_back({OpCode::Ceil,  0, 0}); return true; }
                if (fn == "round") { if (!checkArity(1)) return false; code.push_back({OpCode::Round, 0, 0}); return true; }
                if (fn == "sign")  { if (!checkArity(1)) return false; code.push_back({OpCode::Sign,  0, 0}); return true; }
                if (fn == "mod")   { if (!checkArity(2)) return false; code.push_back({OpCode::Mod,   0, 0}); return true; }
                if (fn == "min")   { if (!checkArity(2)) return false; code.push_back({OpCode::Min,   0, 0}); return true; }
                if (fn == "max")   { if (!checkArity(2)) return false; code.push_back({OpCode::Max,   0, 0}); return true; }
                if (fn == "pow")   { if (!checkArity(2)) return false; code.push_back({OpCode::Pow,   0, 0}); return true; }
                if (fn == "clamp") { if (!checkArity(3)) return false; code.push_back({OpCode::Clamp, 0, 0}); return true; }

                err = "Unknown function '" + fn + "'";
                return false;
            }
        }
        return false;
    }

    std::shared_ptr<CompiledProgram> compileInternal(const std::string& source) {
        auto prog = std::make_shared<CompiledProgram>();

        std::unordered_map<std::string, VarDef> vars;
        std::unordered_map<std::string, FuncDef> funcs;
        std::vector<std::string> varOrder;

        std::istringstream iss(source);
        std::string rawLine;
        int lineNum = 0;

        while (std::getline(iss, rawLine)) {
            ++lineNum;
            // Strip comments (# or //)
            auto hashPos = rawLine.find('#');
            if (hashPos != std::string::npos) rawLine = rawLine.substr(0, hashPos);
            auto slashPos = rawLine.find("//");
            if (slashPos != std::string::npos) rawLine = rawLine.substr(0, slashPos);

            std::string line = trim(rawLine);
            if (line.empty()) continue;

            // Find single '=' assignment (not '==', '<=', '>=', '!=')
            size_t eqPos = std::string::npos;
            int parenDepth = 0;
            for (size_t i = 0; i < line.size(); ++i) {
                if (line[i] == '(') ++parenDepth;
                else if (line[i] == ')') --parenDepth;
                else if (line[i] == '=' && parenDepth == 0) {
                    bool prevOp = (i > 0 && (line[i - 1] == '<' || line[i - 1] == '>' || line[i - 1] == '!' || line[i - 1] == '='));
                    bool nextEq = (i + 1 < line.size() && line[i + 1] == '=');
                    if (!prevOp && !nextEq) {
                        eqPos = i;
                        break;
                    }
                }
            }

            if (eqPos == std::string::npos) {
                // Treat bare expression as y = <line>
                VarDef vd;
                vd.name = "y";
                vd.rhs = line;
                vd.lineNum = lineNum;
                if (vars.find("y") == vars.end()) varOrder.push_back("y");
                vars["y"] = std::move(vd);
                continue;
            }

            std::string lhs = trim(line.substr(0, eqPos));
            std::string rhs = trim(line.substr(eqPos + 1));
            if (lhs.empty() || rhs.empty()) {
                prog->errorMessage = "Line " + std::to_string(lineNum) + ": Empty left or right side of '='";
                return prog;
            }

            // Check for function definition: Name(param)
            auto lp = lhs.find('(');
            auto rp = lhs.rfind(')');
            if (lp != std::string::npos && rp == lhs.size() - 1) {
                std::string fname = trim(lhs.substr(0, lp));
                std::string pname = trim(lhs.substr(lp + 1, rp - lp - 1));
                if (fname.empty() || pname.empty()) {
                    prog->errorMessage = "Line " + std::to_string(lineNum) + ": Invalid function signature '" + lhs + "'";
                    return prog;
                }
                FuncDef fd;
                fd.name = fname;
                fd.paramName = pname;
                fd.rhs = rhs;
                fd.lineNum = lineNum;
                funcs[fname] = std::move(fd);
            } else {
                VarDef vd;
                vd.name = lhs;
                vd.rhs = rhs;
                vd.lineNum = lineNum;
                if (vars.find(lhs) == vars.end()) varOrder.push_back(lhs);
                vars[lhs] = std::move(vd);
            }
        }

        if (vars.find("y") == vars.end()) {
            prog->errorMessage = "Missing output equation 'y = ...'";
            return prog;
        }

        // Parse all function bodies
        for (auto& kv : funcs) {
            err.clear();
            kv.second.ast = parseExpression(kv.second.rhs);
            if (!kv.second.ast) {
                prog->errorMessage = "Line " + std::to_string(kv.second.lineNum) + ": " + err;
                return prog;
            }
        }

        // Parse all variable expressions
        for (auto& kv : vars) {
            err.clear();
            kv.second.ast = parseExpression(kv.second.rhs);
            if (!kv.second.ast) {
                prog->errorMessage = "Line " + std::to_string(kv.second.lineNum) + ": " + err;
                return prog;
            }
        }

        // Topological sort of variables so y can be written at the top (Desmos style)
        // while helper variables (t, u, v, r, p, d, m, n, z...) are evaluated first.
        std::vector<std::string> sortedVars;
        std::unordered_map<std::string, int> visitState; // 0=unvisited, 1=visiting, 2=done

        std::function<bool(const std::string&)> dfs = [&](const std::string& name) -> bool {
            int st = visitState[name];
            if (st == 2) return true;
            if (st == 1) {
                prog->errorMessage = "Circular variable dependency involving '" + name + "'";
                return false;
            }
            visitState[name] = 1;
            auto it = vars.find(name);
            if (it != vars.end()) {
                std::vector<std::string> deps;
                collectDeps(it->second.ast.get(), funcs, "", deps);
                for (const auto& d : deps) {
                    if (vars.find(d) != vars.end()) {
                        if (!dfs(d)) return false;
                    }
                }
                sortedVars.push_back(name);
            }
            visitState[name] = 2;
            return true;
        };

        if (!dfs("y")) return prog;

        // Assign slots: 0 = x, 1..54 = user vars
        std::unordered_map<std::string, int32_t> varSlots;
        varSlots["x"] = 0;
        int32_t nextSlot = 1;
        for (const auto& name : sortedVars) {
            if (nextSlot >= 54) {
                prog->errorMessage = "Too many variables (max 53)";
                return prog;
            }
            varSlots[name] = nextSlot++;
        }

        // Emit bytecode in topological order
        for (const auto& name : sortedVars) {
            err.clear();
            if (!emitNode(vars[name].ast.get(), prog->code, varSlots, funcs, "", -1, 0)) {
                prog->errorMessage = "Line " + std::to_string(vars[name].lineNum) + ": " + err;
                return prog;
            }
            prog->code.push_back({OpCode::StoreVar, varSlots[name], 0.0});
        }

        prog->numVars = nextSlot;
        prog->outputVarSlot = varSlots["y"];
        prog->valid = true;
        return prog;
    }
};

} // namespace mathsynth
