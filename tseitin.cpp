#include "tseitin.h"

#include <sstream>

// Defined in lexer.l
extern int tseitin_lex_parse_string(const char* str);
extern int tseitin_lex_parse_file(FILE* fp);

namespace {
TseitinBuilder g_builder;
ParseResult* g_active_result = nullptr;
} // namespace

void TseitinBuilder::reset() {
    var_names_.clear();
    var_to_id_.clear();
    clauses_.clear();
    aux_count_ = 0;
}

int TseitinBuilder::make_var(const std::string& name) {
    auto it = var_to_id_.find(name);
    if (it != var_to_id_.end()) {
        return it->second;
    }
    int id = static_cast<int>(var_names_.size()) + 1;
    var_names_.push_back(name);
    var_to_id_[name] = id;
    return id;
}

int TseitinBuilder::make_aux() {
    std::string name;
    do {
        if (aux_count_ < 26) {
            name = std::string(1, static_cast<char>('A' + aux_count_));
        } else {
            name = "T" + std::to_string(aux_count_ + 1);
        }
        ++aux_count_;
    } while (var_to_id_.find(name) != var_to_id_.end());

    return make_var(name);
}

int TseitinBuilder::make_not(int lit) {
    return -lit;
}

int TseitinBuilder::make_and(int lhs, int rhs) {
    // t <-> (lhs & rhs)
    // (!t | lhs) & (!t | rhs) & (t | !lhs | !rhs)
    int t = make_aux();
    clauses_.push_back({-t, lhs});
    clauses_.push_back({-t, rhs});
    clauses_.push_back({t, -lhs, -rhs});
    return t;
}

int TseitinBuilder::make_or(int lhs, int rhs) {
    // t <-> (lhs | rhs)
    // (!t | lhs | rhs) & (t | !lhs) & (t | !rhs)
    int t = make_aux();
    clauses_.push_back({-t, lhs, rhs});
    clauses_.push_back({t, -lhs});
    clauses_.push_back({t, -rhs});
    return t;
}

int TseitinBuilder::make_implies(int lhs, int rhs) {
    // t <-> (lhs -> rhs), equivalent to t <-> (!lhs | rhs)
    // (!t | !lhs | rhs) & (t | lhs) & (t | !rhs)
    int t = make_aux();
    clauses_.push_back({-t, -lhs, rhs});
    clauses_.push_back({t, lhs});
    clauses_.push_back({t, -rhs});
    return t;
}

int TseitinBuilder::make_equiv(int lhs, int rhs) {
    // t <-> (lhs <-> rhs)
    // (!t | !lhs | rhs) & (!t | lhs | !rhs) & (t | !lhs | !rhs) & (t | lhs | rhs)
    int t = make_aux();
    clauses_.push_back({-t, -lhs, rhs});
    clauses_.push_back({-t, lhs, -rhs});
    clauses_.push_back({t, -lhs, -rhs});
    clauses_.push_back({t, lhs, rhs});
    return t;
}

std::string TseitinBuilder::format_literal(int lit) const {
    bool negated = (lit < 0);
    int id = negated ? -lit : lit;
    const std::string& name = var_names_.at(static_cast<size_t>(id - 1));
    return negated ? ("!" + name) : name;
}

std::string TseitinBuilder::finish(int root_lit) const {
    std::ostringstream oss;
    oss << format_literal(root_lit);
    for (const auto& clause : clauses_) {
        oss << '&';
        if (clause.size() == 1) {
            oss << format_literal(clause[0]);
        } else {
            oss << '(';
            for (size_t i = 0; i < clause.size(); ++i) {
                if (i > 0) {
                    oss << '|';
                }
                oss << format_literal(clause[i]);
            }
            oss << ')';
        }
    }
    return oss.str();
}

int tseitin_make_var(const char* name) {
    return g_builder.make_var(name);
}

int tseitin_make_not(int lit) {
    return g_builder.make_not(lit);
}

int tseitin_make_and(int lhs, int rhs) {
    return g_builder.make_and(lhs, rhs);
}

int tseitin_make_or(int lhs, int rhs) {
    return g_builder.make_or(lhs, rhs);
}

int tseitin_make_implies(int lhs, int rhs) {
    return g_builder.make_implies(lhs, rhs);
}

int tseitin_make_equiv(int lhs, int rhs) {
    return g_builder.make_equiv(lhs, rhs);
}

void tseitin_finish_formula(int root_lit) {
    if (g_active_result != nullptr) {
        g_active_result->cnf_formulas.push_back(g_builder.finish(root_lit));
    }
    g_builder.reset();
}

void tseitin_report_error(const char* msg, int line_no) {
    if (g_active_result != nullptr) {
        g_active_result->ok = false;
        std::ostringstream oss;
        oss << "Parse error on line " << line_no << ": " << (msg ? msg : "syntax error");
        g_active_result->error_message = oss.str();
    }
}

ParseResult parse_formulas_from_string(const std::string& content) {
    ParseResult result;
    g_builder.reset();
    g_active_result = &result;
    int rc = tseitin_lex_parse_string(content.c_str());
    g_active_result = nullptr;
    g_builder.reset();
    if (rc != 0 && result.ok) {
        result.ok = false;
        result.error_message = "Parse failed";
    }
    return result;
}

ParseResult parse_formulas_from_file(const std::string& filename) {
    ParseResult result;
    FILE* fp = std::fopen(filename.c_str(), "r");
    if (fp == nullptr) {
        result.ok = false;
        result.error_message = "Cannot open input file: " + filename;
        return result;
    }
    g_builder.reset();
    g_active_result = &result;
    int rc = tseitin_lex_parse_file(fp);
    g_active_result = nullptr;
    g_builder.reset();
    std::fclose(fp);
    if (rc != 0 && result.ok) {
        result.ok = false;
        result.error_message = "Parse failed";
    }
    return result;
}
