#ifndef MATHLOGIC_TSEITIN_H
#define MATHLOGIC_TSEITIN_H

#include <cstdio>
#include <string>
#include <unordered_map>
#include <vector>

class TseitinBuilder {
public:
    void reset();

    int make_var(const std::string& name);
    int make_not(int lit);
    int make_and(int lhs, int rhs);
    int make_or(int lhs, int rhs);
    int make_implies(int lhs, int rhs);
    int make_equiv(int lhs, int rhs);

    std::string finish(int root_lit) const;

    const std::vector<std::vector<int>>& clauses() const { return clauses_; }
    std::string format_literal(int lit) const;

private:
    int make_aux();

    std::vector<std::string> var_names_;
    std::unordered_map<std::string, int> var_to_id_;
    std::vector<std::vector<int>> clauses_;
    int aux_count_ = 0;
};

struct ParseResult {
    bool ok = true;
    std::vector<std::string> cnf_formulas;
    std::string error_message;
};

// Parse one or more propositional formulas (one per line) into 3-CNF strings.
ParseResult parse_formulas_from_string(const std::string& content);
ParseResult parse_formulas_from_file(const std::string& filename);

// C-linkage callbacks invoked by Flex/Bison during parsing.
int tseitin_make_var(const char* name);
int tseitin_make_not(int lit);
int tseitin_make_and(int lhs, int rhs);
int tseitin_make_or(int lhs, int rhs);
int tseitin_make_implies(int lhs, int rhs);
int tseitin_make_equiv(int lhs, int rhs);
void tseitin_finish_formula(int root_lit);
void tseitin_report_error(const char* msg, int line_no);

#endif // MATHLOGIC_TSEITIN_H
