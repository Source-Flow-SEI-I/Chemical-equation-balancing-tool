#include "c_api.h"
#include <cstdio>
#include <cstring>
#include <string>

static void run(const char* eq) {
    char out[4096], note[512], err[512];
    int rc = che_balance_auto(eq, out, sizeof(out), note, sizeof(note), err, sizeof(err));
    if (rc == CHE_OK)
        std::printf("OK   %-40s => %s\n      note: %s\n", eq, out, note);
    else
        std::printf("ERR  %-40s => rc=%d %s\n", eq, rc, err);
}

int main() {
    // Combustion: needs 3 O2 and 3 H2O added (water auto).
    run("C2H5OH + O2 -> CO2");
    // Hydrolysis: needs water on left.
    run("Al4C3 -> Al(OH)3 + CH4");
    // Water-gas: needs H2 on right.
    run("C + H2O -> CO");
    // Ionic charge neutrality.
    run("H+ + OH- -> H2O");
    // Already balanced; should add nothing.
    run("H2 + O2 -> H2O");
    // Redox ionic: MnO4- + Fe2+ (acidic) -> Mn2+ + Fe3+
    run("MnO4^- + Fe^2+ + H+ -> Mn^2+ + Fe^3+");
    // Charge-inconsistent (only cation, no anion) -> should error.
    run("Na+ -> Na");
    return 0;
}
