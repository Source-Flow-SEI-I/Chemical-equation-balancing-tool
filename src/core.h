// Chemical equation balancer core.
// Parses chemical formulas and solves for the smallest positive integer
// coefficients via Gaussian elimination over rationals.
#pragma once

#include <cstdint>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

namespace balancer {

// A rational number used for exact Gaussian elimination.
struct Frac {
    std::int64_t num;
    std::int64_t den;

    Frac(std::int64_t n, std::int64_t d = 1) : num(n), den(d) {
        if (den < 0) { num = -num; den = -den; }
        if (num == 0) { den = 1; return; }
        std::int64_t g = gcd(abs64(num), abs64(den));
        num /= g; den /= g;
    }

    static std::int64_t gcd(std::int64_t a, std::int64_t b) {
        while (b) { std::int64_t t = a % b; a = b; b = t; }
        return a;
    }
    static std::int64_t abs64(std::int64_t v) { return v < 0 ? -v : v; }

    Frac operator+(const Frac& o) const {
        return Frac(num * o.den + o.num * den, den * o.den);
    }
    Frac operator-(const Frac& o) const {
        return Frac(num * o.den - o.num * den, den * o.den);
    }
    Frac operator*(const Frac& o) const {
        return Frac(num * o.num, den * o.den);
    }
    Frac operator/(const Frac& o) const {
        return Frac(num * o.den, den * o.num);
    }
    Frac operator-() const { return Frac(-num, den); }
    bool operator==(const Frac& o) const { return num * o.den == o.num * den; }
    bool operator!=(const Frac& o) const { return !(*this == o); }
};

// element symbol -> atom count for one species (after parsing a formula).
using Composition = std::map<std::string, std::int64_t>;

// Parses a chemical formula like "Ca(OH)2" into an element-count map.
// Supports nested parentheses/brackets and subscripts.
Composition parseFormula(const std::string& formula);

// A species with its (optional) ionic charge stripped out.
struct ChargedSpecies {
    std::string name;        // original token, e.g. "SO4^2-" or "H+"
    std::string formula;     // formula part without charge, e.g. "SO4", "H"
    Composition comp;        // element -> count for the formula part
    std::int64_t charge;     // net charge (+1, -2, 0, ...)
};

// Splits a species token into (formula part, charge). Supports the caret form
// "SO4^2-" / "Fe^3+" / "Na^+" and a bare trailing sign for +/-1 ("H+", "OH-").
// A leading coefficient ("2H2") is stripped like in parseFormula.
ChargedSpecies parseSpecies(const std::string& raw);

struct Species {
    std::string name;      // original formula, e.g. "Ca(OH)2"
    Composition comp;      // element -> count
};

struct BalanceResult {
    std::vector<Species> species;   // in original order, reactants first
    std::vector<std::int64_t> coeffs;
    std::string equation;            // e.g. "2H2 + O2 -> 2H2O"
};

// Parses "a + b -> c + d" (arrow variants: ->, =, =>, + between sides are
// allowed via a separator list) and returns minimal positive integer coefficients.
// Throws std::runtime_error with a human-readable message on failure.
BalanceResult balanceEquation(const std::vector<std::string>& reactants,
                              const std::vector<std::string>& products);

// Result of the auto water/hydrogen balancer.
struct AutoBalanceResult {
    std::vector<ChargedSpecies> species; // original reactants then products
    std::vector<std::int64_t> coeffs;    // coefficient per species (all > 0)
    std::int64_t h2oLeft, h2oRight;       // H2O added to each side (0 if none)
    std::int64_t h2Left, h2Right;         // H2 added to each side (0 if none)
    std::int64_t chargeLeft, chargeRight; // total ionic charge per side
    bool chargeNeutral;                    // chargeLeft == chargeRight
    std::string equation;                 // fully formatted, e.g. "C2H5OH + 3O2 -> 2CO2 + 3H2O"
    std::string note;                     // human note (what was added / charge status)
};

// Balances the reaction, automatically adding H2O and/or H2 to either side as
// needed so that every element and the total charge balance (charge
// neutrality). H2O/H2 are neutral, so they fix H and O atoms; the charge of
// the given species must itself be consistent for the equation to be neutral.
// Throws std::runtime_error if it cannot be balanced even with H2O/H2.
AutoBalanceResult balanceAuto(const std::vector<std::string>& reactants,
                              const std::vector<std::string>& products);

// Splits an equation string like "H2 + O2 -> H2O" on the first occurrence of
// one of the arrows, then splits each side on '+'.
void parseSides(const std::string& equation,
                std::vector<std::string>& reactants,
                std::vector<std::string>& products);

}  // namespace balancer
