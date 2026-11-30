// Fuzz the `cbc` CLI on an LP-format model: `cbc input.lp -maxNodes 20 -threads 0 -solve -quit`.
// Reaches CoinLpIO::readLp (a different parser from MPS), then the same solve path.
#include "cbc_fuzz_common.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  cbcfuzz::init();
  std::string path = cbcfuzz::write_file("input.lp", data, size);
  std::vector<std::string> args = {path};
  for (auto &s : cbcfuzz::solve_tail()) args.push_back(s);
  cbcfuzz::run_cbc(args);
  return 0;
}
