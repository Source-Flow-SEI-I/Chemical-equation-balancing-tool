// Minimal CLI: print the balanced equation, or the error message.
#include "c_api.h"
#include <cstdio>
#include <cstring>
#include <string>

int main(int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: %s \"H2 + O2 -> H2O\"\n", argv[0]);
        return 2;
    }
    std::string eq;
    for (int i = 1; i < argc; ++i) {
        if (i > 1) eq += " ";
        eq += argv[i];
    }
    char out[4096], err[512];
    int rc = che_balance(eq.c_str(), out, sizeof(out), err, sizeof(err));
    if (rc == CHE_OK) {
        std::printf("%s\n", out);
        return 0;
    }
    std::fprintf(stderr, "error: %s\n", err);
    return rc;
}
