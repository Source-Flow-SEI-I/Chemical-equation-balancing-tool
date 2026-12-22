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

ChargedSpecies parseSpecies(const std::string& raw) {
    std::string tok = trim(raw);
    ChargedSpecies cs;
    cs.name = raw;
    std::string formulaPart;
    std::int64_t charge = 0;

    size_t caret = tok.find('^');
    if (caret != std::string::npos) {
        // Caret form: "SO4^2-", "Fe^3+", "Na^+".
        formulaPart = tok.substr(0, caret);
        std::string cstr = tok.substr(caret + 1);
        std::string digits;
        char sign = 0;
        for (char d : cstr) {
            if (std::isdigit(static_cast<unsigned char>(d))) digits += d;
            else if (d == '+' || d == '-') sign = d;
        }
        if (sign == 0)
            throw std::runtime_error("bad charge notation in '" + raw + "'");
        std::int64_t mag = digits.empty() ? 1 : std::stoll(digits);
        charge = (sign == '+') ? mag : -mag;
    } else if (!tok.empty() && (tok.back() == '+' || tok.back() == '-')) {
        // Bare trailing sign means +/-1: "H+", "OH-", "Na+".
        charge = (tok.back() == '+') ? 1 : -1;
        formulaPart = tok.substr(0, tok.size() - 1);
    } else {
        charge = 0;
        formulaPart = tok;
    }
    cs.formula = formulaPart;
    cs.charge = charge;
    cs.comp = parseFormula(formulaPart);  // also strips any leading coefficient
    return cs;
}

static std::vector<std::string> splitPlus(const std::string& side) {
    // A '+' is a species SEPARATOR only when it is preceded by whitespace (or
    // is the first character). A '+' glued to a formula (no space before) is a
    // charge suffix, e.g. "H+", and stays with the token. '|' is always a
    // separator.
    std::vector<std::string> out;
    std::string cur;
    for (size_t i = 0; i < side.size(); ++i) {
        char c = side[i];
        if (c == '|') {
            out.push_back(cur);
            cur.clear();
        } else if (c == '+') {
            bool precededBySpace = (i == 0) ||
                std::isspace(static_cast<unsigned char>(side[i - 1]));
            if (precededBySpace) {
                out.push_back(cur);
                cur.clear();
            } else {
                cur += c;  // charge suffix, keep with the token
            }
        } else {
            cur += c;
        }
    }
    out.push_back(cur);
    std::vector<std::string> res;
    for (auto& t : out)
        if (!trim(t).empty()) res.push_back(trim(t));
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

AutoBalanceResult balanceAuto(const std::vector<std::string>& reactants,
                             const std::vector<std::string>& products) {
    // Parse all species with charges; reactants first, then products.
    std::vector<ChargedSpecies> sp;
    for (auto& s : reactants) sp.push_back(parseSpecies(s));
    for (auto& s : products) sp.push_back(parseSpecies(s));
    int n = static_cast<int>(sp.size());
    int rSplit = static_cast<int>(reactants.size());

    // Element list; H and O are always present because H2O/H2 introduce them.
    std::set<std::string> elset;
    for (auto& s : sp)
        for (auto& kv : s.comp) elset.insert(kv.first);
    elset.insert("H");
    elset.insert("O");
    std::vector<std::string> elements(elset.begin(), elset.end());
    auto indexOf = [&](const std::string& e) {
        for (int i = 0; i < static_cast<int>(elements.size()); ++i)
            if (elements[i] == e) return i;
        return -1;
    };
    int idxH = indexOf("H"), idxO = indexOf("O");
    int m = static_cast<int>(elements.size());

    // Matrix A: (m element rows + 1 charge row) x (n given + 4 aux columns).
    // Aux columns: n+0 h2oL, n+1 h2oR, n+2 h2L, n+3 h2R (signed to that side).
    int cols = n + 4;
    std::vector<std::vector<Frac>> A(m + 1, std::vector<Frac>(cols, Frac(0)));
    for (int c = 0; c < n; ++c) {
        int sgn = (c < rSplit) ? 1 : -1;
        for (int r = 0; r < m; ++r) {
            auto it = sp[c].comp.find(elements[r]);
            if (it != sp[c].comp.end()) A[r][c] = Frac(sgn * it->second, 1);
        }
        A[m][c] = Frac(sgn * sp[c].charge, 1);
    }
    if (idxO >= 0) { A[idxO][n + 0] = Frac(1);  A[idxO][n + 1] = Frac(-1); }
    if (idxH >= 0) {
        A[idxH][n + 0] = Frac(2);  A[idxH][n + 1] = Frac(-2);
        A[idxH][n + 2] = Frac(2);  A[idxH][n + 3] = Frac(-2);
    }

    std::vector<int> pivots;
    rref(A, pivots);
    std::vector<int> isPivot(cols, 0);
    for (int p : pivots) isPivot[p] = 1;
    std::vector<int> freeCols;
    for (int c = 0; c < cols; ++c) if (!isPivot[c]) freeCols.push_back(c);
    if (freeCols.empty())
        throw std::runtime_error("equation is overdetermined; cannot balance "
                                 "even with H2O/H2");

    // Enumerate non-empty subsets of the free variables; for each, solve, and
    // keep the candidate with the least water/hydrogen usage.
    auto solveFor = [&](const std::vector<int>& freeSet) {
        std::vector<Frac> x(cols, Frac(0));
        for (int j : freeSet) x[j] = Frac(1);
        for (int pi = 0; pi < static_cast<int>(pivots.size()); ++pi) {
            int p = pivots[pi];
            Frac val = Frac(0);
            for (int j : freeSet) val = val - A[pi][j] * x[j];
            x[p] = val;
        }
        return x;
    };

    struct Cand { std::vector<std::int64_t> intv; int auxSum; int total; };
    Cand best;
    bool haveBest = false;
    int fcount = static_cast<int>(freeCols.size());
    for (int mask = 1; mask < (1 << fcount); ++mask) {
        std::vector<int> freeSet;
        for (int b = 0; b < fcount; ++b)
            if (mask & (1 << b)) freeSet.push_back(freeCols[b]);
        std::vector<Frac> xf = solveFor(freeSet);
        std::int64_t lcm = 1;
        for (int c = 0; c < cols; ++c) lcm = std::lcm(lcm, xf[c].den);
        std::vector<std::int64_t> intv(cols);
        for (int c = 0; c < cols; ++c) intv[c] = xf[c].num * (lcm / xf[c].den);
        std::int64_t g = 0;
        for (int c = 0; c < cols; ++c) g = std::gcd(g, intv[c] < 0 ? -intv[c] : intv[c]);
        if (g != 0) for (int c = 0; c < cols; ++c) intv[c] /= g;
        // Make the given species all positive.
        int gneg = 0, gpos = 0;
        for (int c = 0; c < n; ++c) {
            if (intv[c] < 0) ++gneg;
            else if (intv[c] > 0) ++gpos;
        }
        if (gneg > 0 && gpos > 0) continue;        // mixed sign: not a valid ray
        if (gneg > 0) for (int c = 0; c < cols; ++c) intv[c] = -intv[c];
        bool ok = true;
        for (int c = 0; c < n; ++c) if (intv[c] <= 0) { ok = false; break; }
        if (!ok) continue;
        for (int c = n; c < cols; ++c) if (intv[c] < 0) { ok = false; break; }
        if (!ok) continue;
        int auxSum = static_cast<int>(intv[n + 0] + intv[n + 1] + intv[n + 2] + intv[n + 3]);
        int total = 0;
        for (int c = 0; c < cols; ++c) total += intv[c];
        if (!haveBest || auxSum < best.auxSum ||
            (auxSum == best.auxSum && total < best.total)) {
            best.intv = intv; best.auxSum = auxSum; best.total = total;
            haveBest = true;
        }
    }
    if (!haveBest)
        throw std::runtime_error("equation cannot be balanced even with H2O "
                                 "and H2 (atoms or charge inconsistent)");

    AutoBalanceResult res;
    res.species = sp;
    res.coeffs.assign(best.intv.begin(), best.intv.begin() + n);
    res.h2oLeft = best.intv[n + 0];
    res.h2oRight = best.intv[n + 1];
    res.h2Left = best.intv[n + 2];
    res.h2Right = best.intv[n + 3];
    res.chargeLeft = 0;
    res.chargeRight = 0;
    for (int c = 0; c < n; ++c) {
        if (c < rSplit) res.chargeLeft += best.intv[c] * sp[c].charge;
        else res.chargeRight += best.intv[c] * sp[c].charge;
    }
    res.chargeNeutral = (res.chargeLeft == res.chargeRight);

    // Format the equation, placing H2O/H2 on the side where they were added.
    std::ostringstream os;
    bool any = false;
    auto addTerm = [&](std::int64_t coeff, const std::string& name) {
        if (coeff <= 0) return;
        if (any) os << " + ";
        if (coeff != 1) os << coeff;
        os << name;
        any = true;
    };
    for (int c = 0; c < rSplit; ++c) addTerm(best.intv[c], trim(sp[c].name));
    addTerm(res.h2oLeft, "H2O");
    addTerm(res.h2Left, "H2");
    os << " -> ";
    any = false;
    for (int c = rSplit; c < n; ++c) addTerm(best.intv[c], trim(sp[c].name));
    addTerm(res.h2oRight, "H2O");
    addTerm(res.h2Right, "H2");
    res.equation = os.str();

    // Note what was added and the charge status.
    std::ostringstream ns;
    bool addedAny = false;
    auto noteAdd = [&](std::int64_t c, const char* side, const char* what) {
        if (c <= 0) return;
        ns << (addedAny ? "; " : "") << "added " << c << " " << what
           << " (" << side << ")";
        addedAny = true;
    };
    noteAdd(res.h2oLeft, "left", "H2O");
    noteAdd(res.h2oRight, "right", "H2O");
    noteAdd(res.h2Left, "left", "H2");
    noteAdd(res.h2Right, "right", "H2");
    res.note = addedAny ? ns.str() : "no water/hydrogen needed";
    if (!res.chargeNeutral)
        res.note += "  [charge not neutral: left=" +
                    std::to_string(res.chargeLeft) + " right=" +
                    std::to_string(res.chargeRight) + "]";
    return res;
}

}  // namespace balancer
