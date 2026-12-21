// Implementation of the chemical equation balancer core.
#include "core.h"

#include <cctype>
#include <cmath>
#include <cstring>
#include <algorithm>
#include <numeric>
#include <set>
#include <sstream>
#include <stdexcept>

namespace balancer {

static std::string trim(const std::string& s) {
    size_t a = 0, b = s.size();
    while (a < b && std::isspace(static_cast<unsigned char>(s[a]))) ++a;
    while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) --b;
    return s.substr(a, b - a);
}

// Read a run of decimal digits starting at s[i]; advances i past them.
static std::int64_t readNumber(const std::string& s, size_t& i) {
    if (i >= s.size() || !std::isdigit(static_cast<unsigned char>(s[i]))) return 1;
    std::int64_t v = 0;
    while (i < s.size() && std::isdigit(static_cast<unsigned char>(s[i]))) {
        v = v * 10 + (s[i] - '0');
        if (v > 1000000) throw std::runtime_error("number too large in '" + s + "'");
        ++i;
    }
    return v;
}

Composition parseFormula(const std::string& formula) {
    std::string f = trim(formula);
    // Strip a leading coefficient (digits before the first letter / paren),
    // e.g. "2H2" -> "H2". It is ignored; coefficients are recomputed.
    size_t start = 0;
    while (start < f.size() && std::isdigit(static_cast<unsigned char>(f[start]))) ++start;
    f = f.substr(start);
    if (f.empty())
        throw std::runtime_error("empty formula");

    // Stack of element->count maps; the last map is the innermost group.
    // Always access the current group as stack.back() (never hold a reference,
    // since push_back invalidates it).
    std::vector<Composition> stack;
    stack.push_back({});

    size_t i = 0;
    while (i < f.size()) {
        char c = f[i];
        if (std::isupper(static_cast<unsigned char>(c))) {
            // Read element symbol: uppercase + optional lowercase.
            size_t j = i + 1;
            if (j < f.size() && std::islower(static_cast<unsigned char>(f[j]))) ++j;
            std::string elem = f.substr(i, j - i);
            i = j;
            std::int64_t count = 1;
            if (i < f.size() && std::isdigit(static_cast<unsigned char>(f[i])))
                count = readNumber(f, i);
            if (elem.empty())
                throw std::runtime_error("bad element in '" + formula + "'");
            stack.back()[elem] += count;
        } else if (c == '(' || c == '[') {
            stack.push_back({});
            ++i;
        } else if (c == ')' || c == ']') {
            ++i;
            std::int64_t mult = 1;
            if (i < f.size() && std::isdigit(static_cast<unsigned char>(f[i])))
                mult = readNumber(f, i);
            if (stack.size() <= 1)
                throw std::runtime_error("unbalanced parenthesis in '" + formula + "'");
            Composition group = stack.back();
            stack.pop_back();
            for (auto& kv : group) stack.back()[kv.first] += kv.second * mult;
        } else if (std::isalpha(static_cast<unsigned char>(c)) ||
                   std::isdigit(static_cast<unsigned char>(c))) {
            // Stray character that didn't fit the grammar (e.g. a lowercase
            // without a preceding uppercase). Skip to avoid an infinite loop.
            ++i;
        } else {
            // Unknown separator character inside the formula.
            throw std::runtime_error("unexpected character '" + std::string(1, c) +
                                     "' in '" + formula + "'");
        }
    }
    if (stack.size() != 1)
        throw std::runtime_error("unbalanced parenthesis in '" + formula + "'");
    if (stack.back().empty())
        throw std::runtime_error("no elements in '" + formula + "'");
    return stack.back();
}

static std::vector<std::string> splitPlus(const std::string& side) {
    std::vector<std::string> out;
    std::string cur;
    for (char c : side) {
        if (c == '+' || c == '|') {  // '|' tolerated as an alternative split
            out.push_back(trim(cur));
            cur.clear();
        } else {
            cur += c;
        }
    }
    out.push_back(trim(cur));
    std::vector<std::string> res;
    for (auto& t : out)
        if (!t.empty()) res.push_back(t);
    if (res.empty()) throw std::runtime_error("empty side in equation");
    return res;
}

void parseSides(const std::string& equation, std::vector<std::string>& reactants,
                std::vector<std::string>& products) {
    std::string eq = trim(equation);
    // Candidate arrows with their byte-length in UTF-8.
    struct Arrow { const char* s; size_t len; };
    const Arrow arrows[] = {"->", 2, "=>", 2, "\xe2\x86\x92", 3, "=", 1};  // ", "=>", "→", "="
    size_t best = std::string::npos;
    size_t bestLen = 0;
    for (auto& a : arrows) {
        size_t p = eq.find(a.s);
        if (p != std::string::npos && (best == std::string::npos || p < best)) {
            best = p;
            bestLen = a.len;
        }
    }
    if (best == std::string::npos)
        throw std::runtime_error("no arrow (use '->', '=' or '=>') found");
    std::string left = eq.substr(0, best);
    std::string right = eq.substr(best + bestLen);
    reactants = splitPlus(left);
    products = splitPlus(right);
}

// ---- Nullspace over fractions via Gauss-Jordan --------------------------

static void rref(std::vector<std::vector<Frac>>& A, std::vector<int>& pivots) {
    int m = static_cast<int>(A.size());
    int n = m ? static_cast<int>(A[0].size()) : 0;
    pivots.clear();
    int row = 0;
    for (int col = 0; col < n && row < m; ++col) {
        int pivot = -1;
        for (int r = row; r < m; ++r)
            if (A[r][col] != Frac(0)) { pivot = r; break; }
        if (pivot == -1) continue;
        std::swap(A[row], A[pivot]);
        Frac inv = A[row][col] == Frac(0) ? Frac(1) : Frac(1) / A[row][col];
        for (int c = 0; c < n; ++c) A[row][c] = A[row][c] * inv;
        for (int r = 0; r < m; ++r) {
            if (r == row) continue;
            Frac f = A[r][col];
            if (f == Frac(0)) continue;
            for (int c = 0; c < n; ++c) A[r][c] = A[r][c] - f * A[row][c];
        }
        pivots.push_back(col);
        ++row;
    }
}

BalanceResult balanceEquation(const std::vector<std::string>& reactants,
                             const std::vector<std::string>& products) {
    // Build species list with compositions.
    std::vector<Species> species;
    for (auto& s : reactants) species.push_back({s, parseFormula(s)});
    for (auto& s : products) species.push_back({s, parseFormula(s)});

    // Distinct element list.
    std::vector<std::string> elements;
    {
        std::set<std::string> seen;
        for (auto& sp : species)
            for (auto& kv : sp.comp)
                if (seen.insert(kv.first).second) elements.push_back(kv.first);
    }

    int m = static_cast<int>(elements.size());
    int n = static_cast<int>(species.size());
    int rSplit = static_cast<int>(reactants.size());

    // Matrix A: element rows x species cols. Reactants positive, products negative.
    std::vector<std::vector<Frac>> A(m, std::vector<Frac>(n, Frac(0)));
    for (int c = 0; c < n; ++c) {
        int sign = (c < rSplit) ? 1 : -1;
        for (int r = 0; r < m; ++r) {
            auto it = species[c].comp.find(elements[r]);
            if (it != species[c].comp.end())
                A[r][c] = Frac(sign * it->second, 1);
        }
    }

    std::vector<int> pivots;
    rref(A, pivots);

    // Free columns.
    std::vector<int> pivotSet(n, 0);
    for (int p : pivots) pivotSet[p] = 1;
    std::vector<int> freeCols;
    for (int c = 0; c < n; ++c) if (!pivotSet[c]) freeCols.push_back(c);

    if (freeCols.empty())
        throw std::runtime_error("equation has no solution (inconsistent)");
    if (freeCols.size() > 1)
        throw std::runtime_error("equation is under-determined; "
                                 "add a product or reactant to fix it");

    int free = freeCols[0];
    // Solve: each pivot row gives pivot_var = -A[row][free] (free set to 1).
    std::vector<Frac> x(n, Frac(0));
    x[free] = Frac(1);
    for (int p : pivots) {
        int row = static_cast<int>(std::find(pivots.begin(), pivots.end(), p) - pivots.begin());
        x[p] = -(A[row][free]);
    }

    // Convert to integers: multiply by LCM of denominators, then divide GCD.
    std::int64_t lcm = 1;
    for (int c = 0; c < n; ++c) {
        int64_t d = x[c].den;
        lcm = std::lcm(lcm, d);
    }
    std::vector<std::int64_t> intv(n);
    for (int c = 0; c < n; ++c) intv[c] = x[c].num * (lcm / x[c].den);

    std::int64_t g = 0;
    for (int c = 0; c < n; ++c) {
        std::int64_t v = intv[c] < 0 ? -intv[c] : intv[c];
        g = std::gcd(g, v);
    }
    for (int c = 0; c < n; ++c) intv[c] /= g;

    // The null vector of a valid equation is one sign; flip to all-positive.
    bool anyPos = false, anyNeg = false;
    for (int c = 0; c < n; ++c) {
        if (intv[c] > 0) anyPos = true;
        if (intv[c] < 0) anyNeg = true;
    }
    if (anyNeg && !anyPos)
        for (int c = 0; c < n; ++c) intv[c] = -intv[c];

    for (int c = 0; c < n; ++c)
        if (intv[c] <= 0)
            throw std::runtime_error("equation cannot be balanced with the "
                                     "given species");

    BalanceResult res;
    res.species = species;
    res.coeffs = intv;
    // Format.
    std::ostringstream os;
    auto writeSide = [&](int a, int b) {
        for (int c = a; c < b; ++c) {
            if (c > a) os << " + ";
            if (intv[c] != 1) os << intv[c];
            os << species[c].name;
        }
    };
    writeSide(0, rSplit);
    os << " -> ";
    writeSide(rSplit, n);
    res.equation = os.str();
    return res;
}

}  // namespace balancer
