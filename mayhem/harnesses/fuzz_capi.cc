// Fuzz the C API (Cbc_C_Interface.h): Cbc_newModel, Cbc_readMps, Cbc_solve and the result getters.
// The CLI never goes through Cbc_C_Interface.cpp (model buffering, name hashing, its own solve path).
#include "cbc_fuzz_common.h"
#include "Cbc_C_Interface.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  cbcfuzz::init();
  std::string path = cbcfuzz::write_file("input.mps", data, size);
  Cbc_Model *m = Cbc_newModel();
  try {
    if (Cbc_readMps(m, path.c_str()) == 0) {
      Cbc_setLogLevel(m, 0);
      Cbc_setMaximumNodes(m, 20);
      Cbc_solve(m);
      int n = Cbc_getNumCols(m);
      const double *x = Cbc_getColSolution(m);
      volatile double acc = Cbc_getObjValue(m) + Cbc_getBestPossibleObjValue(m);
      if (x)
        for (int i = 0; i < n; i++) acc = acc + x[i];
      const double *act = Cbc_getRowActivity(m);
      int r = Cbc_getNumRows(m);
      if (act)
        for (int i = 0; i < r; i++) acc = acc + act[i];
      (void)acc;
    }
  } catch (...) {
  }
  Cbc_deleteModel(m);
  return 0;
}
