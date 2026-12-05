#include <cassert>
#include <cctype>
#include <fstream>
#include <iostream>
#include <set>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

#include "tseitin.h"

namespace {

// Independent recursive-descent evaluator for propositional formulas,
// used as an oracle to verify Tseitin 3-CNF equisatisfiability.
class FormulaEvaluator {
public:
    FormulaEvaluator(const std::string& expr, const std::unordered_map<std::string, bool>& env)
        : s_(expr), env_(env), pos_(0) {}

    bool evaluate() {
        bool val = parse_equiv();
        skip_ws();
        if (pos_ != s_.size()) {
            throw std::runtime_error("Unexpected trailing char in formula: " + s_.substr(pos_));
        }
        return val;
    }

private:
    void skip_ws() {
        while (pos_ < s_.size() && std::isspace(static_cast<unsigned char>(s_[pos_]))) {
            ++pos_;
        }
    }

    bool parse_equiv() {
        bool lhs = parse_implies();
        while (true) {
            skip_ws();
            if (pos_ < s_.size() && s_[pos_] == '=') {
                ++pos_;
                bool rhs = parse_implies();
                lhs = (lhs == rhs);
            } else {
                break;
            }
        }
        return lhs;
    }

    bool parse_implies() {
        bool lhs = parse_or();
        skip_ws();
        if (pos_ < s_.size() && s_[pos_] == '$') {
            ++pos_;
            bool rhs = parse_implies(); // right-associative
            return (!lhs) || rhs;
        }
        return lhs;
    }

    bool parse_or() {
        bool lhs = parse_and();
        while (true) {
            skip_ws();
            if (pos_ < s_.size() && s_[pos_] == '|') {
                ++pos_;
                bool rhs = parse_and();
                lhs = lhs || rhs;
            } else {
                break;
            }
        }
        return lhs;
    }

    bool parse_and() {
        bool lhs = parse_not();
        while (true) {
            skip_ws();
            if (pos_ < s_.size() && s_[pos_] == '&') {
                ++pos_;
                bool rhs = parse_not();
                lhs = lhs && rhs;
            } else {
                break;
            }
        }
        return lhs;
    }

    bool parse_not() {
        skip_ws();
        if (pos_ < s_.size() && s_[pos_] == '!') {
            ++pos_;
            return !parse_not();
        }
        return parse_primary();
    }

    bool parse_primary() {
        skip_ws();
        if (pos_ < s_.size() && s_[pos_] == '(') {
            ++pos_;
            bool val = parse_equiv();
            skip_ws();
            if (pos_ >= s_.size() || s_[pos_] != ')') {
                throw std::runtime_error("Missing closing paren");
            }
            ++pos_;
            return val;
        }
        if (pos_ < s_.size() && std::islower(static_cast<unsigned char>(s_[pos_]))) {
            size_t start = pos_;
            while (pos_ < s_.size() &&
                   (std::isalnum(static_cast<unsigned char>(s_[pos_])) || s_[pos_] == '_')) {
                ++pos_;
            }
            std::string name = s_.substr(start, pos_ - start);
            return env_.at(name);
        }
        throw std::runtime_error("Unexpected token in evaluator at pos " + std::to_string(pos_));
    }

    const std::string& s_;
    const std::unordered_map<std::string, bool>& env_;
    size_t pos_;
};

std::vector<std::string> collect_vars(const std::string& formula) {
    std::set<std::string> vars;
    for (size_t i = 0; i < formula.size();) {
        if (std::islower(static_cast<unsigned char>(formula[i]))) {
            size_t start = i;
            while (i < formula.size() &&
                   (std::isalnum(static_cast<unsigned char>(formula[i])) || formula[i] == '_')) {
                ++i;
            }
            vars.insert(formula.substr(start, i - start));
        } else {
            ++i;
        }
    }
    return std::vector<std::string>(vars.begin(), vars.end());
}

struct Literal {
    std::string var;
    bool negated;
};

using Clause = std::vector<Literal>;

// Parse a 3-CNF string of the form "A&(!A|B|!c)&(B|c)" and validate 3-CNF structure.
std::vector<Clause> parse_and_validate_3cnf(const std::string& cnf) {
    std::vector<Clause> clauses;
    size_t pos = 0;
    auto parse_lit = [&]() -> Literal {
        bool neg = false;
        if (pos < cnf.size() && cnf[pos] == '!') {
            neg = true;
            ++pos;
        }
        size_t start = pos;
        while (pos < cnf.size() &&
               (std::isalnum(static_cast<unsigned char>(cnf[pos])) || cnf[pos] == '_')) {
            ++pos;
        }
        if (pos == start) {
            throw std::runtime_error("Expected variable in 3-CNF at pos " + std::to_string(pos));
        }
        return Literal{cnf.substr(start, pos - start), neg};
    };

    while (pos < cnf.size()) {
        Clause clause;
        if (cnf[pos] == '(') {
            ++pos;
            clause.push_back(parse_lit());
            while (pos < cnf.size() && cnf[pos] == '|') {
                ++pos;
                clause.push_back(parse_lit());
            }
            if (pos >= cnf.size() || cnf[pos] != ')') {
                throw std::runtime_error("Expected ')' in 3-CNF: " + cnf);
            }
            ++pos;
        } else {
            clause.push_back(parse_lit());
        }
        if (clause.empty() || clause.size() > 3) {
            throw std::runtime_error("Clause violates 3-CNF width (size=" +
                                     std::to_string(clause.size()) + "): " + cnf);
        }
        clauses.push_back(clause);

        if (pos < cnf.size()) {
            if (cnf[pos] != '&') {
                throw std::runtime_error("Expected '&' between clauses in 3-CNF: " + cnf);
            }
            ++pos;
        }
    }
    if (clauses.empty()) {
        throw std::runtime_error("Empty 3-CNF");
    }
    return clauses;
}

// Check whether the CNF is satisfiable under a fixed assignment to original variables
// using unit propagation + backtracking over auxiliary variables.
bool is_cnf_sat_under(const std::vector<Clause>& clauses,
                      std::unordered_map<std::string, int>& assign) {
    // assign: 0 = false, 1 = true, absent = unassigned
    std::vector<std::string> assigned_here;

    // Unit propagation loop
    bool changed = true;
    while (changed) {
        changed = false;
        for (const auto& clause : clauses) {
            bool satisfied = false;
            int unassigned_count = 0;
            Literal last_unassigned{"", false};

            for (const auto& lit : clause) {
                auto it = assign.find(lit.var);
                if (it == assign.end()) {
                    ++unassigned_count;
                    last_unassigned = lit;
                } else {
                    bool val = (it->second != 0);
                    if (lit.negated) val = !val;
                    if (val) {
                        satisfied = true;
                        break;
                    }
                }
            }
            if (satisfied) continue;
            if (unassigned_count == 0) {
                for (const auto& v : assigned_here) assign.erase(v);
                return false;
            }
            if (unassigned_count == 1) {
                assign[last_unassigned.var] = last_unassigned.negated ? 0 : 1;
                assigned_here.push_back(last_unassigned.var);
                changed = true;
            }
        }
    }

    // Find an unassigned variable if any remains
    std::string branch_var;
    for (const auto& clause : clauses) {
        bool satisfied = false;
        for (const auto& lit : clause) {
            auto it = assign.find(lit.var);
            if (it != assign.end()) {
                bool val = (it->second != 0);
                if (lit.negated) val = !val;
                if (val) {
                    satisfied = true;
                    break;
                }
            }
        }
        if (satisfied) continue;
        for (const auto& lit : clause) {
            if (assign.find(lit.var) == assign.end()) {
                branch_var = lit.var;
                break;
            }
        }
        if (!branch_var.empty()) break;
    }

    bool ok = false;
    if (branch_var.empty()) {
        ok = true;
    } else {
        assign[branch_var] = 1;
        if (is_cnf_sat_under(clauses, assign)) {
            ok = true;
        } else {
            assign[branch_var] = 0;
            ok = is_cnf_sat_under(clauses, assign);
        }
        assign.erase(branch_var);
    }

    for (const auto& v : assigned_here) assign.erase(v);
    return ok;
}

void verify_formula(const std::string& formula) {
    ParseResult res = parse_formulas_from_string(formula);
    if (!res.ok || res.cnf_formulas.size() != 1) {
        throw std::runtime_error("Failed to parse formula '" + formula + "': " + res.error_message);
    }
    const std::string& cnf = res.cnf_formulas[0];
    std::vector<Clause> clauses = parse_and_validate_3cnf(cnf);

    std::vector<std::string> vars = collect_vars(formula);
    assert(vars.size() <= 10);
    size_t total_assignments = static_cast<size_t>(1) << vars.size();

    for (size_t mask = 0; mask < total_assignments; ++mask) {
        std::unordered_map<std::string, bool> eval_env;
        std::unordered_map<std::string, int> cnf_assign;
        for (size_t i = 0; i < vars.size(); ++i) {
            bool val = ((mask >> i) & 1u) != 0;
            eval_env[vars[i]] = val;
            cnf_assign[vars[i]] = val ? 1 : 0;
        }
        FormulaEvaluator evaluator(formula, eval_env);
        bool expected = evaluator.evaluate();
        bool actual = is_cnf_sat_under(clauses, cnf_assign);
        if (expected != actual) {
            throw std::runtime_error("Truth-table mismatch for formula '" + formula +
                                     "' -> 3-CNF '" + cnf + "'");
        }
    }
    std::cout << "[PASS] " << formula << "  ==>  " << cnf << std::endl;
}

void verify_file(const std::string& path) {
    std::ifstream in(path);
    if (!in.is_open()) {
        throw std::runtime_error("Cannot open test file: " + path);
    }
    std::vector<std::string> formulas;
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (!line.empty()) {
            formulas.push_back(line);
        }
    }

    ParseResult file_res = parse_formulas_from_file(path);
    if (!file_res.ok || file_res.cnf_formulas.size() != formulas.size()) {
        throw std::runtime_error("Batch file parse mismatch for " + path + ": " +
                                 file_res.error_message);
    }

    for (const auto& f : formulas) {
        verify_formula(f);
    }
}

void verify_large_aux_count() {
    // Formula with > 26 binary operators to verify auxiliary variable naming beyond 'Z'.
    std::string formula = "a";
    for (int i = 0; i < 30; ++i) {
        formula = "(" + formula + "&b)";
    }
    verify_formula(formula);
}

void verify_syntax_error() {
    ParseResult res = parse_formulas_from_string("a & & b\n");
    if (res.ok) {
        throw std::runtime_error("Expected syntax error for invalid formula 'a & & b'");
    }
    std::cout << "[PASS] Syntax error caught: " << res.error_message << std::endl;
}

} // namespace

int main() {
    const std::string source_dir = MATHLOGIC_SOURCE_DIR;

    // 1. All formulas from original repository files
    verify_file(source_dir + "/file/input.txt");
    verify_file(source_dir + "/file/test.txt");

    // 2. Edge cases: atoms, negation, precedence, associativity, whitespace
    verify_formula("a");
    verify_formula("!a");
    verify_formula("!!a");
    verify_formula("!!!a");
    verify_formula("a | b & c");
    verify_formula("!a & !b | c");
    verify_formula("a $ b $ c");
    verify_formula("a = b = c");
    verify_formula("((p = q) = (r = s))");

    // 3. > 26 auxiliary variables
    verify_large_aux_count();

    // 4. Error handling
    verify_syntax_error();

    std::cout << "All Tseitin 3-CNF tests passed!" << std::endl;
    return 0;
}
