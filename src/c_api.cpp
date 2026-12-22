#include "c_api.h"
#include "core.h"

#include <cstring>
#include <map>
#include <stdexcept>
#include <string>

// Copy at most (size-1) bytes from src into dst, always NUL-terminating.
static void safeCopy(char* dst, int size, const std::string& src) {
    if (size <= 0) return;
    size_t n = src.size();
    if (n >= static_cast<size_t>(size)) n = size - 1;
    std::memcpy(dst, src.data(), n);
    dst[n] = '\0';
}

extern "C" int che_balance(const char* equation,
                           char* out, int out_size,
                           char* err, int err_size) {
    try {
        std::vector<std::string> reactants, products;
        balancer::parseSides(equation, reactants, products);
        auto res = balancer::balanceEquation(reactants, products);

        if (out != nullptr && out_size > 0) {
            // Reserve enough room; CHE_ERR_BUFFER if truncated.
            if (res.equation.size() >= static_cast<size_t>(out_size)) {
                if (err != nullptr)
                    safeCopy(err, err_size, std::string("output buffer too small"));
                return CHE_ERR_BUFFER;
            }
            safeCopy(out, out_size, res.equation);
        }
        return CHE_OK;
    } catch (const std::exception& e) {
        if (err != nullptr) safeCopy(err, err_size, e.what());
        // Distinguish "no consistent solution" from a parse error.
        std::string msg = e.what();
        if (msg.find("no solution") != std::string::npos ||
            msg.find("cannot be balanced") != std::string::npos ||
            msg.find("under-determined") != std::string::npos)
            return CHE_ERR_NO_SOLUTION;
        return CHE_ERR_INPUT;
    }
}

extern "C" int che_parse_formula(const char* formula,
                                 char* out, int out_size,
                                 char* err, int err_size) {
    try {
        auto comp = balancer::parseFormula(formula);
        std::string s;
        for (auto& kv : comp) {
            if (!s.empty()) s += " ";
            s += kv.first + ":" + std::to_string(kv.second);
        }
        safeCopy(out, out_size, s);
        return CHE_OK;
    } catch (const std::exception& e) {
        if (err != nullptr) safeCopy(err, err_size, e.what());
        return CHE_ERR_INPUT;
    }
}

extern "C" int che_balance_auto(const char* equation,
                                char* out, int out_size,
                                char* note, int note_size,
                                char* err, int err_size) {
    try {
        std::vector<std::string> reactants, products;
        balancer::parseSides(equation, reactants, products);
        auto res = balancer::balanceAuto(reactants, products);
        if (out != nullptr && out_size > 0 &&
            res.equation.size() >= static_cast<size_t>(out_size))
            return CHE_ERR_BUFFER;
        safeCopy(out, out_size, res.equation);
        safeCopy(note, note_size, res.note);
        return CHE_OK;
    } catch (const std::exception& e) {
        if (err != nullptr) safeCopy(err, err_size, e.what());
        return CHE_ERR_NO_SOLUTION;
    }
}
