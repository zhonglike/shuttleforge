// wfphys_dump: WFPH physics-file inspection tool (WF-M5-008 P1).
//
// Usage: wfphys_dump <file.wfphys>
// Prints the inspection report for a valid WFPH file (header,
// sections, body ids / descriptor hashes, verified SHA-256) and
// exits 0. For a corrupt or unsupported file it prints the named
// rejection reason and exits 1. The dump is an inspection aid
// only; the binary file remains the storage format.

#include <cstdint>
#include <fstream>
#include <iostream>
#include <vector>

#include "weftforge/physics/physics_save_format.h"

int main(int argc, char** argv) {
  if (argc != 2) {
    std::cerr << "usage: wfphys_dump <file.wfphys>\n";
    return 2;
  }
  std::ifstream in(argv[1], std::ios::binary);
  if (!in) {
    std::cerr << "wfphys_dump: cannot open " << argv[1] << "\n";
    return 2;
  }
  std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(in)),
                                  std::istreambuf_iterator<char>());
  auto inspection = wf::physics::inspect_physics_file(bytes);
  if (!inspection) {
    std::cout << "REJECTED: " << inspection.error().message << "\n";
    return 1;
  }
  std::cout << inspection.value().dump_text;
  return 0;
}
