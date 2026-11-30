// Fuzz the basis-file reader: `cbc model.mps -basisIn input.bas -maxNodes 20 ... -solve -quit` with a
// fixed, named model. Reaches ClpSimplex::readBasis -> CoinMpsIO's card reader on an MPS basis file
// (XU/XL/UL/LL name pairs), then the solve warm-started from the parsed basis.
#include "cbc_fuzz_common.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  cbcfuzz::init();
  const std::string &model = cbcfuzz::fixed_model();
  std::string path = cbcfuzz::write_file("input.bas", data, size);
  std::vector<std::string> args = {model, "-basisIn", path};
  for (auto &s : cbcfuzz::solve_tail()) args.push_back(s);
  cbcfuzz::run_cbc(args);
  return 0;
}
