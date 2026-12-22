// C ABI exposed to Python (ctypes).
//
// All strings are UTF-8. Functions are thread-safe.
//
// che_balance("H2 + O2 -> H2O", out, out_size, err, err_size)
//   returns 0 on success (balanced equation in `out`), or a nonzero
//   error code with a human-readable message in `err`.
#pragma once

// Export the C symbols from the shared library. On MSVC the caller must mark
// them __declspec(dllexport) (when building the library) / dllimport (when
// importing). On GCC/Clang the default visibility already exports them.
#if defined(_WIN32)
#  if defined(CHEM_BALANCER_EXPORTS)
#    define CHEM_API __declspec(dllexport)
#  else
#    define CHEM_API __declspec(dllimport)
#  endif
#else
#  define CHEM_API
#endif

#ifdef __cplusplus
extern "C" {
#endif

// Error codes.
enum {
    CHE_OK = 0,
    CHE_ERR_INPUT = 1,    // could not parse the equation / a formula
    CHE_ERR_NO_SOLUTION = 2,  // no consistent set of coefficients
    CHE_ERR_BUFFER = 3      // output buffer too small
};

CHEM_API int che_balance(const char* equation,
                         char* out, int out_size,
                         char* err, int err_size);

CHEM_API int che_parse_formula(const char* formula,
                               char* out, int out_size,
                               char* err, int err_size);

// Auto-balance, adding H2O/H2 as needed for atom + charge balance.
// Fills `out` with the balanced equation and `note` with what was added.
CHEM_API int che_balance_auto(const char* equation,
                              char* out, int out_size,
                              char* note, int note_size,
                              char* err, int err_size);

#ifdef __cplusplus
}
#endif
